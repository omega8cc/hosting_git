<?php

/**
 * Implementation of hook_drush_command().
 */
function provision_git_pull_drush_command() {
  // @TODO: Move to provision_git_drush_command().
  $items['provision-git-pull'] = array(
    'description' => 'Executes "git pull".',
    'bootstrap' => DRUSH_BOOTSTRAP_DRUSH,
    'options' => array(
      'reset' => 'Resets any working tree changes that would block a rebase.  USE WITH CAUTION',
      'repo_path' => 'Optional: force a repository path. Defaults to the site or platform dir.',
      'force_repo_path_as_toplevel' => 'Stop Git from looking in parent directories. Defaults to FALSE.',
    ),
    'aliases' => array('pull'),
  );
  return $items;
}



/**
 * Pre provision-git-pull hook
 */
function drush_provision_pre_provision_git_pull() {
  provision_git_is_repo();
}

/**
 * Why a pull cannot work, found out before it changes a file, or an empty string.
 *
 * The repository is asked for the branch only when a reset would throw changes
 * away, as that is one connection more for each pull; else a pull that cannot
 * work costs nothing, and says itself why.
 */
function _provision_git_pull_refusal($git_path) {
  $kept = ' ' . dt('Nothing was changed.') . ' ';
  $push = _provision_git_can_push(d()->repo_url)
    ? dt('Run Git commit with "Push to Remote" checked, also when there is nothing to commit')
    : _provision_git_no_push_words();
  list($type, $ref) = _provision_git_where($git_path, drush_get_option('git_ref_known', d()->git_ref));
  if ($type === 'tag') {
    return dt('The code stands on the tag !ref, not on a branch, so there is nothing to pull.', array('!ref' => $ref)) . $kept . dt('Run Git checkout with the name of a branch.');
  }
  if ($type === 'commit') {
    return dt('The code stands on the commit !ref, not on a branch, so there is nothing to pull.', array('!ref' => $ref)) . $kept . dt('Run Git checkout with the name of a branch.');
  }
  if ($type !== 'branch') {
    return '';
  }

  if (!_provision_git_follows($git_path, $ref)) {
    return dt('The branch !ref on this server follows no branch of the repository, so there is nothing to pull.', array('!ref' => $ref)) . $kept
      . $push . (_provision_git_can_push(d()->repo_url) ? ': ' . dt('it makes the branch there.') : '');
  }
  drush_shell_cd_and_exec($git_path, 'git -c core.fileMode=false update-index -q --refresh');
  if (drush_get_option('reset') != TRUE || drush_shell_cd_and_exec($git_path, 'git -c core.fileMode=false diff-index --quiet --ignore-submodules=none HEAD --')) {
    return '';
  }
  list($remote, $merge) = _provision_git_follows($git_path, $ref);
  $there = _provision_git_remote_commit($git_path, $remote, $merge);
  if ($there === FALSE) {
    return dt('The repository did not answer, so nothing was pulled.') . $kept . "\n" . implode("\n", drush_shell_exec_output());
  }
  return $there !== '' ? '' : _provision_git_gone_words($ref, $merge) . $kept;
}

/**
 * What a branch follows: the name of the remote and the branch there, or FALSE.
 */
function _provision_git_follows($git_path, $branch) {
  $follows = array();
  foreach (array('remote', 'merge') as $name) {
    $follows[] = _provision_git_answer($git_path, 'git config --get ' . provision_git_quote("branch.$branch.$name"), '/^(\S+)\z/');
  }
  return in_array('', $follows, TRUE) ? FALSE : $follows;
}

/**
 * That the repository has a branch no more.
 */
function _provision_git_gone_words($branch, $merge) {
  return dt('The branch !ref follows !there, and the repository has no such branch any more, so there is nothing to pull. Run Git checkout with the name of another branch, and with "Run git reset --hard before checkout?" unchecked, as it throws your changes away.', array('!ref' => $branch, '!there' => preg_replace('#^refs/heads/#', '', $merge)));
}

/**
 * Implements the provision-git-pull command.
 */
function drush_provision_git_pull() {
  $repo_path = drush_get_option('repo_path');
  $target = d()->name;

  // Before anything is reset or put back. While a rebase or a merge is open the
  // reset at least takes the conflict marks out of the files.
  if (!provision_git_open_work($repo_path . '/.git') && ($why = _provision_git_pull_refusal($repo_path)) !== '') {
    drush_set_error('DRUSH_PROVISION_GIT_PULL_FAILED', $why);
    _provision_git_update_git_meta_data();
    return;
  }

  // Only git reset --hard if option says so.
  if (drush_get_option('reset') == TRUE) {
    provision_backend_invoke($target, 'provision-git-reset');
  }
  else {
    _provision_git_put_back($repo_path);
  }

  // Execute git pull --rebase
  // @TODO: make rebase optional as well??  Haven't thought this through yet.
  // The mode of a file is BOA's on this server, not a change of the owner's.
  if (_provision_git_exec_with($repo_path, 'git -c core.fileMode=false pull --rebase', _provision_git_committer($repo_path))) {
    drush_log(dt('Git repository !path pulled.', array('!path' => $repo_path)), 'ok');
    drush_log(implode("\n", drush_shell_exec_output()), 'ok');

    // Submodule in git? lets update those.
    if (file_exists($repo_path . '/.gitmodules')) {
      drush_shell_cd_and_exec($repo_path, 'git submodule init');
      drush_log(implode("\n", drush_shell_exec_output()), 'ok');
      drush_shell_cd_and_exec($repo_path, 'git submodule update');
      drush_log(implode("\n", drush_shell_exec_output()), 'ok');
    }
  }
  else {
    $errors = implode("\n", drush_shell_exec_output());
    list($type, $branch) = _provision_git_where($repo_path);
    if ($type === 'branch' && ($follows = _provision_git_follows($repo_path, $branch)) && _provision_git_remote_commit($repo_path, $follows[0], $follows[1]) === '') {
      $errors = _provision_git_gone_words($branch, $follows[1]) . "\n" . $errors;
    }
    drush_set_error('DRUSH_PROVISION_GIT_PULL_FAILED', dt("Git pull failed in !path.\nThe specific errors are below:\n!errors", array('!path' => $repo_path, '!errors' => $errors)));
  }
  _provision_git_update_git_meta_data();
}

/**
 * Implements hook_post_hosting_TASK_TYPE_task().
 *
 * After pull, run a full hostmaster verify task to ensure git metadata is saved.
 */
function hosting_git_post_hosting_git_pull_task($task, $data) {
  _hosting_git_record_ref($task, $data);
  _hosting_git_verify_site_platform($task);
}
