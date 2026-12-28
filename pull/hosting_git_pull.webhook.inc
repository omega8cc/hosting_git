<?php

/**
 * @file
 * The address a Git service calls after a push.
 */

/**
 * Page callback of git/pull/<node number>/<code>, and of the older
 * git/pull/<context name>/<code> where it was in use before the new one.
 *
 * The answer is plain text, repeats nothing of the call, and has a true status.
 */
function hosting_git_pull_callback($target = '', $code = '') {
  list($http, $message) = _hosting_git_pull_call((string) $target, (string) $code);
  drupal_page_is_cacheable(FALSE);
  drupal_add_http_header('Status', $http);
  drupal_add_http_header('Content-Type', 'text/plain; charset=utf-8');
  print $message . "\n";
}

/**
 * Judge a call and queue the pull. Returns the HTTP status and the answer.
 */
function _hosting_git_pull_call($target, $code) {
  // The same words for an unknown number, a wrong code and a site that is not
  // set to automatic: a guess learns nothing.
  $refused = array('403 Forbidden', t('This address starts no Git pull.'));

  $old = !ctype_digit($target);
  $node = $old ? hosting_context_load($target) : node_load($target);
  if (!is_object($node) || !in_array($node->type, array('site', 'platform'))) {
    return $refused;
  }
  $record = _hosting_git_pull_record($node->nid);
  if (!$record) {
    return $refused;
  }
  $known = $old ? _hosting_git_pull_old_code($node) : _hosting_git_pull_code($node->nid);
  if (($old && !$record->old_address) || !hash_equals($known, $code)) {
    _hosting_git_pull_record_call($node->nid, HOSTING_GIT_WEBHOOK_STATUS_INVALID_CODE);
    return $refused;
  }
  if ($record->pull_method != HOSTING_GIT_PULL_CALLBACK) {
    _hosting_git_pull_record_call($node->nid, HOSTING_GIT_WEBHOOK_STATUS_NOT_AUTOMATIC);
    return $refused;
  }

  // The caller knows the code, so its address is worth showing on the settings
  // page to whoever keeps the list.
  if (variable_get('hosting_git_pull_webhook_last_ip', '') !== ip_address()) {
    variable_set('hosting_git_pull_webhook_last_ip', ip_address());
  }
  if (!hosting_git_pull_webhook_ip_access()) {
    _hosting_git_pull_record_call($node->nid, HOSTING_GIT_WEBHOOK_STATUS_ACCESS_DENIED);
    return array('403 Forbidden', t('Your IP address is not on the list of those that may call.'));
  }
  if (!_hosting_git_pull_is_enabled($node)) {
    _hosting_git_pull_record_call($node->nid, HOSTING_GIT_WEBHOOK_STATUS_NOT_ENABLED);
    return array('503 Service Unavailable', t('The site or platform is not enabled now.'));
  }

  // The new address is in the Git service: the old one has had its day. A
  // look at the address in a browser proves no such thing.
  if (!$old && $record->old_address && $_SERVER['REQUEST_METHOD'] == 'POST') {
    _hosting_git_pull_end_old_address($node->nid);
  }

  $branch = hosting_git_branch($node);
  if ($branch === FALSE) {
    _hosting_git_pull_record_call($node->nid, HOSTING_GIT_WEBHOOK_STATUS_NO_BRANCH);
    return array('200 OK', t('The code stands on no branch: nothing to pull.'));
  }
  if ($branch === NULL) {
    $branch = isset($node->git['git_ref']) ? $node->git['git_ref'] : '';
  }
  $branches = _hosting_git_pull_pushed_branches();
  if (is_array($branches) && !in_array($branch, $branches, TRUE)) {
    _hosting_git_pull_record_call($node->nid, HOSTING_GIT_WEBHOOK_STATUS_OTHER_REF);
    return array('200 OK', t('The push was to another branch: nothing to pull.'));
  }

  $status = _hosting_git_pull_add_task($node->nid);
  _hosting_git_pull_record_call($node->nid, $status);
  if ($status == HOSTING_GIT_WEBHOOK_STATUS_OK) {
    watchdog('hosting_git_pull', 'Git pull of %title queued by a call from @ip.', array('%title' => $node->title, '@ip' => ip_address()), WATCHDOG_INFO);
    return array('200 OK', t('A Git pull is queued.'));
  }
  if ($status == HOSTING_GIT_WEBHOOK_STATUS_WAITING) {
    return array('200 OK', t('A Git pull is waiting already and will take this push with it.'));
  }
  return array('503 Service Unavailable', t('The Git pull could not be queued. Call again in a few minutes.'));
}

/**
 * Whether a pull makes sense in the state the site or platform is in.
 */
function _hosting_git_pull_is_enabled($node) {
  if (hosting_task_outstanding($node->nid, 'delete')) {
    return FALSE;
  }
  if ($node->type == 'site') {
    return $node->site_status == HOSTING_SITE_ENABLED;
  }
  // A locked platform takes no new sites; the ones on it go on.
  return in_array($node->platform_status, array(HOSTING_PLATFORM_ENABLED, HOSTING_PLATFORM_LOCKED));
}

/**
 * The branches a push names, or NULL when the call brings no such data.
 *
 * GitHub and GitLab send one push for each branch, Bitbucket a list. A call in
 * GitHub's other content type, a form field, is not looked into: it pulls.
 */
function _hosting_git_pull_pushed_branches() {
  $data = json_decode(file_get_contents('php://input'), TRUE);
  if (!is_array($data)) {
    return NULL;
  }
  $branches = array();
  if (isset($data['ref']) && is_string($data['ref']) && strpos($data['ref'], 'refs/heads/') === 0) {
    $branches[] = substr($data['ref'], strlen('refs/heads/'));
  }
  if (isset($data['push']['changes']) && is_array($data['push']['changes'])) {
    foreach ($data['push']['changes'] as $change) {
      if (isset($change['new']['name'])) {
        $branches[] = $change['new']['name'];
      }
    }
  }
  return $branches;
}

/**
 * Write down a call: when, from where and what came of it.
 */
function _hosting_git_pull_record_call($nid, $status) {
  db_update('hosting_git_pull')
    ->fields(array(
      'last_call' => REQUEST_TIME,
      'last_pull_status' => $status,
      'last_pull_ip' => ip_address(),
    ))
    ->condition('nid', $nid)
    ->execute();
}

/**
 * Determine if the requesting server is allowed to post.
 */
function hosting_git_pull_webhook_ip_access() {
  return hosting_git_pull_ip_match(ip_address(), _hosting_git_pull_allowed_ips());
}

/**
 * Check whether a given IP address matches a list of allowed ones.
 *
 * An entry is an address or a range (192.168.1.0/24, 2001:db8::/32); what
 * stands after a blank, a comma or a semicolon is a note, and 0.0.0.0/0 is
 * everybody. One that is neither is passed over. Returns TRUE if $list is empty.
 *
 * @param string $ip
 *   The IP address to test.
 * @param array $list
 *   The list to test against.
 */
function hosting_git_pull_ip_match($ip, $list) {
  $list = array_filter(array_map('trim', $list));
  if (!$list) {
    return TRUE;
  }
  $ip = @inet_pton(trim($ip));
  if ($ip === FALSE) {
    return FALSE;
  }
  foreach ($list as $entry) {
    $words = preg_split('/[\s#,;]+/', $entry);
    $parts = explode('/', $words[0], 2);
    $net = @inet_pton($parts[0]);
    if ($net !== FALSE && isset($parts[1]) && $parts[1] === '0') {
      return TRUE;
    }
    if ($net === FALSE || strlen($net) != strlen($ip)) {
      continue;
    }
    $bits = 8 * strlen($net);
    if (isset($parts[1])) {
      $mask = $parts[1];
      if (!ctype_digit($mask) || $mask > $bits) {
        continue;
      }
      $bits = (int) $mask;
    }
    $bytes = $bits >> 3;
    if (strncmp($net, $ip, $bytes) !== 0) {
      continue;
    }
    $rest = $bits & 7;
    if ($rest) {
      $mask = (0xFF << (8 - $rest)) & 0xFF;
      if ((ord($net[$bytes]) & $mask) != (ord($ip[$bytes]) & $mask)) {
        continue;
      }
    }
    return TRUE;
  }
  return FALSE;
}
