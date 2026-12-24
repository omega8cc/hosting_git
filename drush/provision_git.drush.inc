<?php

/**
 * @file
 * Provision/Drush hooks for git commands.
 */

require_once dirname(__FILE__) . '/provision_git.validate.inc';

/**
 * Implementation of hook_drush_command().
 */
function provision_git_drush_command() {
  $items['provision-git-fetch'] = array(
    'description' => 'Executes "git fetch".',
    'bootstrap' => DRUSH_BOOTSTRAP_DRUSH,
    'options' => array(
      'repo_path' => 'Optional: force a repository path. Defaults to the site or platform dir.',
      'force_repo_path_as_toplevel' => 'Stop Git from looking in parent directories. Defaults to FALSE.',
    ),
    'aliases' => array('fetch'),
  );
  $items['provision-git-push'] = array(
    'description' => 'Executes "git push".',
    'bootstrap' => DRUSH_BOOTSTRAP_DRUSH,
    'aliases' => array('push'),
    'options' => array(
      'repo_path' => 'Optional: force a repository path. Defaults to the site or platform dir.',
      'force_repo_path_as_toplevel' => 'Stop Git from looking in parent directories. Defaults to FALSE.',
    ),
  );
  $items['provision-git-commit'] = array(
    'description' => 'Commits all added and changed files to the repository.',
    'bootstrap' => DRUSH_BOOTSTRAP_DRUSH,
    'aliases' => array('commit'),
    'options' => array(
      'message' => 'Optional: The commit message to use. Defaults to a generated message.',
      'push' => 'Push the code after committing. Defaults to FALSE',
      'files' => 'Optional: The files and folders to commit, as a JSON list or one path a line. Defaults to all new and changed files.',
      'name' => 'Optional: The name of the user to commit as.',
      'mail' => 'Optional: The email of the user to commit as.',
      'repo_path' => 'Optional: force a repository path. Defaults to the site or platform dir.',
      'force_repo_path_as_toplevel' => 'Stop Git from looking in parent directories. Defaults to FALSE.',
    ),
  );
  $items['provision-git-reset'] = array(
    'description' => 'Executes "git reset --hard".',
    'bootstrap' => DRUSH_BOOTSTRAP_DRUSH,
    'aliases' => array('reset'),
    'options' => array(
      'repo_path' => 'Optional: force a repository path. Defaults to the site or platform dir.',
      'force_repo_path_as_toplevel' => 'Stop Git from looking in parent directories. Defaults to FALSE.',
    ),
  );
  $items['provision-git-add'] = array(
    'description' => 'Adds files and directories to be committed.',
    'bootstrap' => DRUSH_BOOTSTRAP_DRUSH,
    'aliases' => array('add'),
    'arguments' => array(
      'path' => 'Path to the file or folders you would like to add.',
    ),
    'required-arguments' => TRUE,
    'options' => array(
      'repo_path' => 'Optional: force a repository path. Defaults to the site or platform dir.',
      'force_repo_path_as_toplevel' => 'Stop Git from looking in parent directories. Defaults to FALSE.',
    ),
  );
  $items['provision-git-clone'] = array(
    'description' => 'Git clone a repo in a specified location.',
    'bootstrap' => DRUSH_BOOTSTRAP_DRUSH,
    'arguments' => array(
      'git_url' => dt('The git repository to clone.'),
      'path' => dt('The location where the git repository will be cloned.'),
      'git_ref' => dt('Parameter for the git checkout command'),
    ),
  );

  // Other commands are defined in sub modules.

  return $items;
}

/**
 * Helper for verifying the chosen path is a git repo.
 *
 * @param bool $set_error
 *   Use drush_set_error when it's not a repo, default to TRUE.
 *   Set to FALSE to silently check if a directory is a Git repo.
 *
 * @return bool
 *   TRUE if it's a functional Git repository, FALSE otherwise.
 */
function provision_git_is_repo($repo_path = NULL, $set_error = TRUE) {
  // If no path specified, use the site or platform path of the alias.
  if (!$repo_path) {
    $repo_path = drush_get_option('repo_path');
  }
  if (!$repo_path) {
    if (d()->type === 'site') {
      $repo_path = d()->site_path ? d()->site_path : d()->root;
    } elseif (d()->type == 'platform') {
      $repo_path = d()->platform->root ? d()->platform->root : d()->root;
    }
  }

  // Do not allow /var/aegir to be repo_path.
  // See https://www.drupal.org/node/2893588
  if ($repo_path == '/var/aegir') {
    $repo_path = NULL;
    drush_set_option('repo_path', $repo_path);
    return drush_set_error('PROVISION_GIT_ERROR', dt('Warning: The "repo_path" for this !type is set to "/var/aegir". This is not allowed. Please manually edit the drush alias file in /var/aegir/.drush/!file.alias.drushrc.php.  Option repo_path has been unset.', array(
      '!file' => ltrim(d()->name, '@'),
      '!type' => d()->type,
    )));
  }

  // If repo_path does not exist, or git status returns False, this is not a git repo
  if (!file_exists($repo_path . '/.git/config') || !drush_shell_cd_and_exec($repo_path, 'git status')) {
    if ($set_error) {
      drush_set_error('DRUSH_PROVISION_GIT_PULL_FAILED', dt("Git repository not found in: !path", array('!path' => $repo_path)));
    }
    return FALSE;
  } else {
    // Find the toplevel directory for this git repository
    if (drush_shell_cd_and_exec($repo_path, 'git rev-parse --show-toplevel')) {
      $top_repo_path = implode("\n", drush_shell_exec_output());
    }
    if (drush_get_option('force_repo_path_as_toplevel', FALSE) && realpath($repo_path) != $top_repo_path) {
      if ($set_error) {
        drush_set_error('DRUSH_PROVISION_GIT_PULL_FAILED', dt("Path !path is not the toplevel dir of this Git repository.", array('!path' => $repo_path)));
      }
      return FALSE;
    }
    drush_log(dt("Git repository found in !path", array('!path' => $top_repo_path)), 'ok');
    drush_set_option('repo_path', $top_repo_path);
    return TRUE;
  }
}

/**
 * Pre provision-git-push hook
 */
function drush_provision_pre_provision_git_push() {
  provision_git_is_repo();
}

/**
 * Pre provision-git-commit hook
 */
function drush_provision_pre_provision_git_commit() {
  provision_git_is_repo();
}

/**
 * Pre provision-git-reset hook
 */
function drush_provision_pre_provision_git_reset() {
  provision_git_is_repo();
}

/**
 * Pre provision-git-add hook
 */
function drush_provision_pre_provision_git_add() {
  provision_git_is_repo();
}

/**
 * Pre provision-git-clone hook
 */
function drush_provision_pre_provision_git_clone() {
  // Nothing to do here.
}

/**
 * Implements the provision-git-fetch command.
 */
function drush_provision_git_fetch() {
  $repo_path = drush_get_option('repo_path');
  $target = d()->name;

  if (drush_shell_cd_and_exec($repo_path, 'git fetch')) {
    drush_log(dt('Git repository !path fetched.', array('!path' => $repo_path)), 'ok');
    $out = drush_shell_exec_output();
    if ($out) {
      drush_log(implode("\n", $out), 'ok');
    }
  }
  else {
    return drush_set_error('DRUSH_PROVISION_GIT_FETCH_FAILED', dt("Git fetch failed in !path.\nThe specific errors are below:\n!errors", array('!path' => $repo_path, '!errors' => implode("\n", drush_shell_exec_output()))));
  }
}

/**
 * Implements the provision-git-push command.
 */
function drush_provision_git_push() {
  $repo_path = drush_get_option('repo_path');
  $target = d()->name;

  // Execute git push
  if (drush_shell_cd_and_exec($repo_path, 'git push')) {
    drush_log(dt('Git repository pushed.'), 'ok');
    drush_log(implode("\n", drush_shell_exec_output()), 'ok');
  }
  else {
    return drush_set_error('DRUSH_PROVISION_GIT_PULL_FAILED', dt("Git push failed in !path.\nThe specific errors are below:\n!errors", array('!path' => $repo_path, '!errors' => implode("\n", drush_shell_exec_output()))));
  }
}

/**
 * Implements the provision-git-commit command.
 *
 * It commits in the repository of the site or platform the task runs on, the
 * one provision_git_is_repo() found.
 */
function drush_provision_git_commit() {
  _provision_git_commit(drush_get_option('repo_path'), d()->repo_url);
}

/**
 * Stage the new, changed and deleted files of a repository for a commit.
 *
 * Git lists them and each path is judged here before it is staged. What Aegir
 * or BOA writes for a site or a platform stays out, whatever the repository's
 * own .gitignore says: a new file, one the repository tracks already, one that
 * was named, and one staged before this task. The folders of sites stay out
 * the same way, see _provision_git_site_folders().
 *
 * @param string $git_path
 *   The top folder of the repository.
 * @param array $files
 *   The files and folders to commit, or none for all of them.
 * @param bool $chosen
 *   Whether a person chose the files: then it is an error when none of them
 *   is there. A default that names nothing here only leaves nothing to commit.
 *
 * @return bool
 *   FALSE when an error was set and nothing is to be committed.
 */
function _provision_git_stage($git_path, $files, $chosen = TRUE) {
  $folders = _provision_git_sites_in($git_path);

  $named = '';
  $missing = array();
  foreach ($files as $file) {
    if (!provision_git_file_is_valid($file)) {
      return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', dt('!file is not a file of this repository.', array('!file' => json_encode($file))));
    }
    $named .= ' ' . provision_git_quote($file);
    // A file that is gone from the disk is a deletion to commit when git
    // knows it.
    if (!file_exists($git_path . '/' . $file) && !is_link($git_path . '/' . $file)
      && !drush_shell_cd_and_exec($git_path, 'git --literal-pathspecs ls-files --error-unmatch -- ' . provision_git_quote($file))) {
      $missing[] = $file;
    }
  }
  if ($missing) {
    drush_log(dt('Not in the repository: !files', array('!files' => implode(', ', $missing))), 'warning');
    if ($chosen && count($missing) == count($files)) {
      return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', dt('None of the named files is in the repository.'));
    }
  }

  // What was staged before is unstaged first: then it is new or changed like
  // the rest. A staged removal stays: it takes such a file out of the
  // repository. Only another site's files are not for a site's task to remove.
  $before = _provision_git_paths($git_path, 'git diff --cached --name-status --no-renames -z');
  if ($before === FALSE) {
    return FALSE;
  }
  $before = array_chunk($before, 2);
  $taken = _provision_git_site_folders($git_path, $files, $folders, $before);
  if ($taken === FALSE) {
    return FALSE;
  }
  $left = array('site' => array(), 'other' => array(), 'new' => array(), 'tracked' => array());
  $staged = array();
  foreach ($before as $change) {
    list($status, $file) = $change;
    list($why, $name) = _provision_git_left_out($git_path, $file, $folders, $taken);
    if ($why !== '' && ($status !== 'D' || $why === 'other')) {
      $staged[] = provision_git_quote($file);
      $left[$why === 'held' ? ($status === 'A' ? 'new' : 'tracked') : $why][$name] = $name;
    }
  }
  if ($staged && _provision_git_is_merging($git_path)) {
    // Taken out of an open merge, a change would count as merged and be lost.
    $names = array_merge($left['site'], $left['new'], $left['tracked'], $left['other'] ? array(dt('files of other sites')) : array());
    return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', dt('A merge or a rebase is open in this repository, and it changes what this task leaves out of a commit: !files. Finish it on the command line first.', array('!files' => _provision_git_some($names))));
  }
  foreach (array_chunk($staged, 200) as $chunk) {
    if (!drush_shell_cd_and_exec($git_path, 'git --literal-pathspecs reset -q -- ' . implode(' ', $chunk))) {
      return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', implode("\n", drush_shell_exec_output()));
    }
  }

  $changed = array();
  $unknown = array();
  if (!$missing || count($missing) < count($files)) {
    // Not "ls-files -d": that one takes a file in a folder this user may not
    // enter for a deleted one, and BOA keeps vendor/drush closed.
    drush_shell_cd_and_exec($git_path, 'git update-index -q --refresh');
    $changed = _provision_git_paths($git_path, 'git --literal-pathspecs diff-files --name-status --no-renames --ignore-submodules=dirty -z --' . $named);
    $unknown = _provision_git_paths($git_path, 'git --literal-pathspecs ls-files -z -o --exclude-standard --' . $named);
    if ($changed === FALSE || $unknown === FALSE) {
      return FALSE;
    }
  }
  $add = array();
  $remove = array();
  $nested = array();
  $closed = array();
  foreach (array_chunk($changed, 2) as $change) {
    list($status, $file) = $change;
    $path = $git_path . '/' . $file;
    list($why, $name) = _provision_git_left_out($git_path, $file, $folders, $taken);
    if ($why !== '') {
      $left[$why === 'held' ? 'tracked' : $why][$name] = $name;
    }
    // A file in conflict is taken as it lies there now, or as gone, also when
    // a folder took its place.
    elseif ($status === 'D' || ($status === 'U' && !is_link($path) && (!file_exists($path) || (is_dir($path) && !file_exists($path . '/.git'))))) {
      $remove[$file] = $file;
    }
    else {
      $add[$file] = $file;
    }
  }
  foreach ($unknown as $file) {
    list($why, $name) = _provision_git_left_out($git_path, $file, $folders, $taken);
    if ($why !== '') {
      $left[$why === 'held' ? 'new' : $why][$name] = $name;
    }
    elseif (substr($file, -1) === '/') {
      // Git prints a folder only when it is a repository of its own.
      $nested[] = $file;
    }
    elseif (!is_link($git_path . '/' . $file) && !file_exists($git_path . '/' . $file)) {
      // Its folder is closed to this user, so git cannot take it.
      $closed[] = $file;
    }
    else {
      $add[$file] = $file;
    }
  }

  if ($left['new']) {
    drush_log(dt('Left out of the commit, Aegir or BOA writes them: !files', array('!files' => _provision_git_some($left['new']))), 'ok');
  }
  if ($left['tracked']) {
    drush_log(dt('This repository tracks files that Aegir or BOA writes. Their changes stay out of the commit, and "git rm --cached" takes the files out of the repository: !files', array('!files' => _provision_git_some($left['tracked']))), 'warning');
  }
  if ($left['other']) {
    // The log of a site does not name the other sites of its platform.
    drush_log(dt('Left out of the commit, also where it was staged: @count new, changed or deleted files of other sites on this platform.', array('@count' => count($left['other']))), 'ok');
  }
  if ($left['site']) {
    drush_log(dt('Left out of the commit, the repository has no files of these sites yet: !files. To commit the files of a site, name its folder in the task.', array('!files' => _provision_git_some($left['site']))), 'ok');
  }
  if ($nested) {
    drush_log(dt('Left out of the commit, each is a repository of its own: !files', array('!files' => _provision_git_some($nested))), 'ok');
  }
  if ($closed) {
    drush_log(dt('Left out of the commit, they cannot be read here: !files', array('!files' => _provision_git_some($closed))), 'warning');
  }
  if (!$add && !$remove) {
    if ($files) {
      drush_log(dt('Nothing to add: the named files are unchanged, or left out here or by .gitignore.'), 'ok');
    }
    return TRUE;
  }

  // Removals first: a file can become a folder, and a folder a file or a link.
  return _provision_git_index($git_path, '--force-remove', $remove, dt('Removing deleted files'))
    && _provision_git_index($git_path, '--add --remove --replace', $add, dt('Adding files'));
}

/**
 * Hand a list of files to "git update-index".
 */
function _provision_git_index($git_path, $options, $files, $label) {
  if (!$files) {
    return TRUE;
  }
  // Through a file: the list can be longer than a command may be.
  $list = drush_tempnam('provision_git_');
  if (file_put_contents($list, implode("\0", $files) . "\0") === FALSE) {
    return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', dt('Could not write the list of files to commit.'));
  }
  $output = provision_process('git update-index ' . $options . ' -z --stdin < ' . provision_git_quote($list), $git_path, $label, array(), TRUE, NULL, FALSE);
  if (!drush_get_context('provision_process_result')->isSuccessful()) {
    return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', $output ? $output : dt('!label failed.', array('!label' => $label)));
  }
  return TRUE;
}

/**
 * Where the folders of sites are in a repository.
 *
 * @return array
 *   For provision_git_held_part(): an empty string for the repository of a
 *   site itself, else the possible folders of sites. A platform may be known
 *   by the top of its codebase or by the docroot below it.
 */
function _provision_git_sites_in($git_path) {
  $top = realpath($git_path);
  if (d()->type == 'site' && $top === realpath(d()->site_path)) {
    return array('');
  }
  $root = d()->type == 'platform' ? d()->root : d()->platform->root;
  $root = realpath($root) ?: rtrim($root, '/');
  $folders = array();
  foreach (array($root, $top) as $base) {
    foreach (array('', '/docroot', '/html', '/web') as $docroot) {
      $sites = $base . $docroot . '/sites';
      if (strpos($sites, $top . '/') === 0) {
        $folders[] = substr($sites, strlen($top) + 1);
      }
    }
  }
  return array_unique($folders);
}

/**
 * Whether a merge, a rebase or the like is open in a repository.
 */
function _provision_git_is_merging($git_path) {
  foreach (array('MERGE_HEAD', 'CHERRY_PICK_HEAD', 'REVERT_HEAD', 'rebase-merge', 'rebase-apply') as $name) {
    if (file_exists($git_path . '/.git/' . $name)) {
      return TRUE;
    }
  }
  return FALSE;
}

/**
 * Why a path stays out of a commit.
 *
 * @param array $taken
 *   What _provision_git_site_folders() found.
 *
 * @return array
 *   One of 'other' for a file of another site, 'site' for one in a folder the
 *   repository has nothing of, 'held' for what Aegir or BOA writes, or an empty
 *   string; and the name for the log.
 */
function _provision_git_left_out($git_path, $file, $folders, $taken) {
  $site = _provision_git_site_of($git_path, $file, $folders);
  if ($site !== '' && !isset($taken[$site])) {
    if (d()->type == 'site') {
      return array('other', $file);
    }
    // Not an alias beside the folders, nor a site that is a repository of its
    // own: to name those would not bring them in.
    if (substr($file, -1) !== '/' && !in_array(dirname($file), $folders, TRUE)) {
      return array('site', $site);
    }
  }
  $held = _provision_git_held($git_path, $file, $folders);
  return array($held === '' ? '' : 'held', $held);
}

/**
 * The folder of the site a path belongs to, or an empty string.
 *
 * A site is known as Provision knows one, by its settings.php; what is gone
 * from beside the sites counts as one. An alias there belongs to the site it
 * points at.
 */
function _provision_git_site_of($git_path, $file, $folders) {
  static $known = array();
  foreach ($folders as $folder) {
    if ($folder === '' || !preg_match('#^' . preg_quote($folder, '#') . '/(?!(?:all|default)(?:/|\z))([^/]+)#', $file, $match)) {
      continue;
    }
    $path = $git_path . '/' . $folder . '/' . $match[1];
    if (!isset($known[$path])) {
      $name = $match[1];
      if (is_link($path) && strpos((string) readlink($path), '/') === FALSE) {
        $name = readlink($path);
      }
      $site = $git_path . '/' . $folder . '/' . $name;
      $known[$path] = array(
        $folder . '/' . $name,
        is_file($site . '/settings.php') || is_file($site . '/drushrc.php'),
        file_exists($path),
      );
    }
    if ($known[$path][1] || !$known[$path][2]) {
      return $known[$path][0];
    }
  }
  return '';
}

/**
 * The folders of sites a commit takes files from.
 *
 * A site's task takes them from its own folder only. A platform's task takes
 * them where the repository has files already, and where a folder or a file in
 * it was named.
 *
 * @param string $git_path
 *   The top folder of the repository.
 * @param array $files
 *   The files and folders that were named.
 * @param array $folders
 *   What _provision_git_sites_in() found.
 * @param array $staged
 *   What was staged before the task, each a status and a path.
 *
 * @return array|bool
 *   The folders as keys, or FALSE when an error was set.
 */
function _provision_git_site_folders($git_path, $files, $folders, $staged) {
  $taken = array();
  $top = realpath($git_path);
  if (d()->type == 'site') {
    $own = (string) realpath(d()->site_path);
    if (strpos($own, $top . '/') === 0) {
      $taken[substr($own, strlen($top) + 1)] = TRUE;
    }
    return $taken;
  }
  if (!$folders) {
    return $taken;
  }
  $known = _provision_git_paths($git_path, 'git --literal-pathspecs ls-files -z -- ' . implode(' ', array_map('provision_git_quote', $folders)));
  if ($known === FALSE) {
    return FALSE;
  }
  // A file that is only staged is not in the repository yet, unless a merge
  // brings it or it is a file of the site under a new name.
  $known = array_flip($known);
  $gone = array();
  foreach ($staged as $change) {
    if ($change[0] === 'D') {
      $gone[_provision_git_site_of($git_path, $change[1], $folders)] = TRUE;
    }
  }
  foreach (_provision_git_is_merging($git_path) ? array() : $staged as $change) {
    if ($change[0] === 'A' && !isset($gone[_provision_git_site_of($git_path, $change[1], $folders)])) {
      unset($known[$change[1]]);
    }
  }
  foreach (array_merge(array_keys($known), $files) as $file) {
    $site = _provision_git_site_of($git_path, (string) $file, $folders);
    if ($site !== '') {
      $taken[$site] = TRUE;
    }
  }
  return $taken;
}

/**
 * Show the state of a repository in the log of the task.
 *
 * In the repository of its platform a site's task shows no other site.
 */
function _provision_git_show_status($git_path) {
  $folders = _provision_git_sites_in($git_path);
  if (d()->type != 'site' || $folders === array('')) {
    provision_process('git status', $git_path, dt('Git Status'));
    return;
  }
  $taken = _provision_git_site_folders($git_path, array(), $folders, array());
  $shown = array();
  $lines = _provision_git_paths($git_path, 'git status --porcelain --no-renames -z');
  foreach ($lines ? $lines : array() as $line) {
    $site = _provision_git_site_of($git_path, substr($line, 3), $folders);
    if ($site === '' || isset($taken[$site])) {
      $shown[] = $line;
    }
  }
  drush_log(dt('Git Status') . ': ' . ($shown ? _provision_git_some($shown) : dt('no changes')), 'ok');
}

/**
 * The part of a changed path that stays out of a commit, or an empty string.
 *
 * Beside the names of provision_git_own_files() these are the links Aegir and
 * BOA make, a site's alias next to its folder, services.yml and the js.php of
 * the shared js module in the docroot, and Backdrop's example.sites.php, which
 * Verify copies from sites.php. A services.yml or js.php that is a file, or a
 * link inside the repository, is the owner's.
 */
function _provision_git_held($git_path, $file, $folders) {
  $held = provision_git_held_part($file, $folders);
  if ($held === '' && basename($file) === 'example.sites.php' && in_array(dirname($file), $folders, TRUE)
    && is_file($git_path . '/' . dirname(dirname($file)) . '/core/misc/backdrop.js')) {
    return $file;
  }
  if ($held === '' && is_link($git_path . '/' . $file)) {
    $target = (string) readlink($git_path . '/' . $file);
    foreach ($folders as $folder) {
      // The docroot is the folder that holds "sites"; a site has none.
      $site = $folder === '' ? '' : preg_quote($folder, '#') . '/[^/]+/';
      $shared = $folder === '' ? '' : '|' . preg_quote(substr($folder, 0, -strlen('sites')), '#') . 'js\.php';
      if (($folder !== '' && dirname($file) === $folder && strpos($target, '/') === FALSE)
        || (strpos($target, '/') === 0 && preg_match('#^(?:' . $site . 'services\.yml' . $shared . ')\z#', $file))) {
        return $file;
      }
    }
  }
  return $held;
}

/**
 * The paths a git command prints, each ended by a zero byte.
 *
 * @return array|bool
 *   The paths, or FALSE when the command failed and an error was set.
 */
function _provision_git_paths($git_path, $command) {
  // Through a file: the output of a command comes back as lines, and a line
  // loses the blanks at the end of a name. In braces, so that what git says
  // beside the list stays out of the file; BOA's websh runs no git in a
  // subshell.
  $list = drush_tempnam('provision_git_');
  if (!drush_shell_cd_and_exec($git_path, '{ ' . $command . ' > ' . provision_git_quote($list) . '; }')) {
    return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', dt("Git could not list the files.\n!errors", array('!errors' => implode("\n", drush_shell_exec_output()))));
  }
  return array_filter(explode("\0", (string) file_get_contents($list)), 'strlen');
}

/**
 * Some names for one line of the log.
 */
function _provision_git_some($names) {
  $more = count($names) - 20;
  return implode(', ', array_slice($names, 0, 20)) . ($more > 0 ? ' ' . dt('and @count more', array('@count' => $more)) : '');
}

/**
 * Commit the added and changed files of a repository.
 *
 * @param string $git_path
 *   The top folder of the repository.
 * @param string $git_url
 *   The address it is pushed to.
 * @param bool $chosen
 *   Whether a person chose the files, see _provision_git_stage().
 */
function _provision_git_commit($git_path, $git_url, $chosen = TRUE) {
  if (empty($git_path) || !file_exists($git_path . '/.git/config')) {
    return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', dt('Git repository not found in: !path', array('!path' => $git_path)));
  }

  $files = provision_git_file_list(drush_get_option('files', ''));
  $push = drush_get_option('push', FALSE);
  $name = drush_get_option('name', FALSE);
  $mail = drush_get_option('mail', FALSE);
  $hostmaster_uri = d('hostmaster')->uri;

  // If files were chosen, add those; if none, add everything.
  if (!_provision_git_stage($git_path, $files, $chosen)) {
    return FALSE;
  }

  $target = d()->name;

  //Generate commit message
  $message = array();
  $message[] = "Provision Git Commit";
  $length = strlen(end($message));

  if ($hostmaster_uri) {
    $message[] = "Commited from site $target using $hostmaster_uri";
    $length = strlen(end($message));
  }
  if (drush_get_option('message')) {
    $message[] = str_repeat('=', $length);
    $message[] = drush_get_option('message');
  }

  // Make commit using environment variables for NAME and EMAIL, if specified.
  $env = array();
  if (!empty($name) || !empty($mail)) {
    $message[] = str_repeat('=', $length);
    $message[] = "Committed by user $name <$mail>";
  }
  if (!empty($name)) {
    $env['GIT_AUTHOR_NAME'] = $name;
    $env['GIT_COMMITTER_NAME'] = $name;
  }
  if (!empty($mail)) {
    $env['GIT_AUTHOR_EMAIL'] = $mail;
    $env['GIT_COMMITTER_EMAIL'] = $mail;
  }

  // Implode message array and prepare for command insertion.
  $message = provision_git_quote(implode("\n", $message));

  // Show git status before commit
  _provision_git_show_status($git_path);

  // Git ends with an error when there is nothing to commit, so ask first. A
  // merge is committed also when it changes nothing.
  if (!file_exists($git_path . '/.git/MERGE_HEAD') && drush_shell_cd_and_exec($git_path, 'git diff --cached --quiet')) {
    drush_log(dt('Nothing to commit.'), 'warning');
  }
  else {
    // Run commit process with environment variables.
    $output = provision_process("git commit -m {$message}", $git_path, 'Committing changes', $env, TRUE, NULL, FALSE);
    $process = drush_get_context('provision_process_result');
    if (!$process->isSuccessful()) {
      return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', $output ? $output : dt('Git commit failed.'));
    }
  }

  // Push the result, if desired.
  if ($push) {

    // Do a little pre-check to ensure we don't hang at http password.
    $git_url = parse_url($git_url);
    $scheme = isset($git_url['scheme']) ? $git_url['scheme'] : '';
    if (($scheme == 'http' || $scheme == 'https') && empty($git_url['pass'])) {
      drush_log('http git url detected, with no password. Unable to push to this repository.', 'warning');
      return;
    }
    else {
      provision_process("git push", $git_path, 'Pushing code to remote repository...');
      _provision_git_show_status($git_path);
    }
  }
}

/**
 * Implements the provision-git-reset command.
 */
function drush_provision_git_reset() {
  $repo_path = drush_get_option('repo_path');
  $target = d()->name;

  // Call git reset --hard which resets to the last pulled commit
  if (drush_shell_cd_and_exec($repo_path, 'git reset --hard')) {
    drush_log(dt('Git repository reset.'), 'ok');
    if (file_exists($repo_path . '/.gitmodules')) {
      if (drush_shell_cd_and_exec($repo_path, 'git submodule foreach \'git reset --hard\'')) {
        drush_log(dt('Git submodules reset.'), 'ok');
      }
    }
  }
}

/**
 * Implements the provision-git-clone command.
 */
function drush_provision_git_clone($git_url = '', $path = '', $git_ref = '') {

  // Get URL and path from d()
  // @TODO: Move to a validate hook.
  if (!$git_url) {
    $git_url = d()->repo_url;
  }
  if (!$path) {
    switch (d()->type) {
      case 'site':
        $path = d()->site_path;
        break;
      case 'platform':
      default:
        $path = d()->repo_path;
        break;
    }
  }
  if (!$git_ref) {
    $git_ref = d()->git_ref;
  }

  drush_log(dt('Cloning !url to !path', array('!url' => $git_url, '!path' => $path, 'ok')));

  if (is_dir($path)) {
    return drush_set_error('DRUSH_PROVISION_GIT_CLONE_FAILED', dt('Directory already exists.'));
  }

  $git_url = is_string($git_url) ? trim($git_url) : '';
  if (!provision_git_url_is_valid($git_url)) {
    return drush_set_error('DRUSH_PROVISION_GIT_CLONE_FAILED', dt('Git clone failed: the repository address is empty, starts with a dash or holds control characters.'));
  }
  $command = 'git clone --recursive';
  if ($git_ref) {
    $git_ref = is_string($git_ref) ? trim($git_ref) : '';
    if (!provision_git_ref_is_valid($git_ref)) {
      return drush_set_error('DRUSH_PROVISION_GIT_CLONE_FAILED', dt("Git clone failed: !git_ref is not a name Git accepts for a branch or a tag.", array('!git_ref' => json_encode($git_ref))));
    }
    $command .= ' --branch ' . provision_git_quote($git_ref);
  }
  $command .= ' -- ' . provision_git_quote($git_url) . ' ' . provision_git_quote(trim($path));

  // Try to perform the git clone
  provision_process($command);
}

/**
 * Implements the provision-git-add command.
 */
function drush_provision_git_add($path = '') {
  $repo_path = drush_get_option('repo_path');
  $target = d()->name;

  // Call git add.
  // Seems to pass even if the git add failed.
  // SECURITY: $path is a positional Drush command argument reachable
  // via the Hosting UI Git task or direct CLI invocation. The same
  // file's clone path (drush_provision_git_clone) already uses
  // escapeshellarg(trim($path)); apply the same pattern here.
  // See DECISIONS.md Decision 002.
  if (drush_shell_cd_and_exec($repo_path, 'git add -- ' . provision_git_quote($path))) {
    drush_log(dt('Git add: ' . $path), 'ok');
  }
}


/**
 * Implements drush_hook_provision_verify_validate().
 *
 * This needs to be called in the validate step so that it runs before the
 * Makefile check and the check for a Drupal installation. Those operations,
 * very inconveniently, run in the same function.
 */
function drush_provision_git_provision_verify_validate() {
  if (in_array(d()->type, array('site', 'platform')) && d()->deploy_from_git) {

    switch (d()->type) {
      case 'site':
        $context_type = 'Site';
        $path = d()->site_path;
        // If there's an issue with the site git repo, we end up doing a
        // checkout on the platform, if we aren't careful.
        drush_set_option('force_repo_path_as_toplevel', TRUE);
        break;

      case 'platform':
      default:
        $context_type = 'Platform';
        $path = d()->repo_path;
        break;
    }

    // If the platform path doesn't exist, we will clone it.
    // Sites aren't verified on install, so we need to clone the repo in
    // drush_provision_git_provision_install_validate() instead.
    if (!provision_file()->exists($path)->status()) {
      drush_log(dt("%type path (%path) does not exist. Cloning codebase...", array(
        '%type' => $context_type,
        '%path' => $path,
      )), 'success');
      if (d()->type == 'platform' && !_provision_git_root_is_inside(d()->root, $path)) {
        return drush_set_error('DRUSH_PROVISION_GIT_CLONE_FAILED', dt('The platform root !root is not inside its repository folder !path.', array('!root' => d()->root, '!path' => $path)));
      }
      provision_backend_invoke(d()->name, 'provision-git-clone');
    }
    else {
      drush_log(dt("$context_type path ($path) already exist. Not cloning codebase."), 'notice');
    }
    // A docroot that is a link in the repository may lead out of it. Asked on
    // every Verify: a pull or a checkout can bring the link later.
    if (d()->type == 'platform' && file_exists(d()->root) && _provision_git_root_is_inside(d()->root, $path)
      && !_provision_git_root_is_inside(realpath(d()->root), realpath($path))) {
      return drush_set_error('PROVISION_GIT_ROOT_OUTSIDE', dt('The platform root !root leads out of its repository folder !path.', array('!root' => d()->root, '!path' => $path)));
    }
  }
  else {
    // Check to see if we can puick up on existing Git info.
    if (provision_git_is_repo(NULL, FALSE)) {
      _provision_git_update_git_meta_data();
    }
  }
}

/**
 * Whether a platform root is a repository folder or lies inside it.
 */
function _provision_git_root_is_inside($root, $repo_path) {
  // The panel keeps the repository folder as it was typed, the root tidied.
  $root = rtrim(preg_replace('@/(\.?/)+@', '/', $root . '/'), '/');
  $repo_path = rtrim(preg_replace('@/(\.?/)+@', '/', $repo_path . '/'), '/');
  if ($repo_path === '' || strpos($root . '/', $repo_path . '/') !== 0) {
    return FALSE;
  }
  return !in_array('..', explode('/', substr($root, strlen($repo_path))), TRUE);
}

/**
 * Implements drush_hook_provision_install_validate().
 *
 * The site directory is created in an implementation of
 * drush_hook_pre_COMMAND(). So to clone the site repo first, we need to do it
 * in an earlier hook.
 */
function drush_provision_git_provision_install_validate() {
  if (d()->type === 'site' && d()->deploy_from_git) {
    drush_set_option('force_repo_path_as_toplevel', TRUE);
    drush_log(dt("Cloning site from: " . d()->repo_url), 'ok');
    provision_backend_invoke(d()->name, 'provision-git-clone');
  }
}

/**
 * Implements drush_hook_post_COMMAND().
 */
function drush_provision_git_post_provision_verify() {
  _provision_git_update_git_meta_data();
}

/**
 * Implements drush_hook_post_COMMAND() for provision-delete command.
 *
 * If repo path is different from root, delete it.
 */
function drush_provision_git_post_provision_delete() {
  // If platform has a repo path that is not the root, it must be deleted as well.
  if (d()->type =='platform' && !empty(d()->repo_path) && d()->repo_path != d()->root) {
    drush_log(dt('Deleting repo path at %path', array(
      '%path' => d()->repo_path
    )), 'ok');
    _provision_recursive_delete(d()->repo_path);
  }
}

/**
 * Update the drush context with the git_url and current git_ref.
 */
function _provision_git_update_git_meta_data() {
  if (in_array(d()->type, array('site', 'platform'))) {

    switch (d()->type) {
      case 'site':
        $repo_path = d()->site_path;
        break;

      case 'platform':
      default:
        $repo_path = d()->repo_path;
        break;
    }

    // If the repo path doesn't even contain a git config, do not update metadata.
    if (!file_exists($repo_path . '/.git/config')) {
      drush_set_option('repo_url', '');
      drush_set_option('git_ref', '');
      return;
    }

    if (drush_shell_cd_and_exec($repo_path, 'git config --local --get remote.origin.url')) {
      $repo_url = implode("\n", drush_shell_exec_output());
      drush_set_option('repo_url', $repo_url);
    }
    if (drush_shell_cd_and_exec($repo_path, 'git describe --tags --exact-match || git symbolic-ref -q HEAD')) {
      $temp_git_ref = str_replace('refs/heads/', '',drush_shell_exec_output());
      $git_ref = (!empty($temp_git_ref) && is_string($temp_git_ref)) ? trim($temp_git_ref) : $temp_git_ref;
      drush_set_option('git_ref', $git_ref);
    }
  }
}


/**
 * Implements hook_provision_drupal_create_directories_alter().
 */
function provision_git_provision_drupal_create_directories_alter(&$mkdir, $url) {
  if (d()->type === 'site' && d()->deploy_from_git) {
    // Since we're cloning these directories, don't chmod/chgrp them.
    // We still need sites/$url as it gets 0555 permission otherwise [#2494113].
    unset($mkdir["sites/$url/modules"]);
    unset($mkdir["sites/$url/themes"]);
    unset($mkdir["sites/$url/libraries"]);
  }
}

/**
 * Implements hook_provision_platform_sync_path_alter().
 *
 * Changes the sync_path to ensure that composer-built platforms get all of the
 * code moved to remote servers.
 *
 * @param $sync_path
 */
function provision_git_provision_platform_sync_path_alter(&$sync_path) {
  if (d()->type == 'site') {
    $repo_path = d()->platform->repo_path;
  }
  elseif (d()->type == 'platform') {
    $repo_path = d()->repo_path;
  }
  else {
    return;
  }

  if (!empty($repo_path) && !file_exists($repo_path)) {
    return drush_set_error('PROVISION_ERROR',  dt("Platform path '!path' does not exist.", array(
      '!path' => $repo_path,
    )));
  } elseif ($repo_path != d()->root) {
    $sync_path = $repo_path;
  }
}

/**
 * Register our directory as a place to find provision classes.
 */
function provision_git_register_autoload() {
  static $loaded = FALSE;
  if (!$loaded) {
    $loaded = TRUE;
    $list = drush_commandfile_list();
    $provision_dir = dirname($list['provision']);
    if (is_readable($provision_dir . '/provision.inc')) {
      include_once($provision_dir . '/provision.inc');
      include_once($provision_dir . '/provision.service.inc');
      if (function_exists('provision_autoload_register_prefix')) {
        provision_autoload_register_prefix('Provision_', dirname(__FILE__));
      }
    }
  }
}

/**
 * Implements hook_drush_init().
 */
function provision_git_drush_init() {
  provision_git_register_autoload();
}

/**
 *  Implements hook_provision_services().
 */
function provision_git_provision_services() {
  provision_git_register_autoload();
  return array('git' => NULL);
}

/**
 * Implements drush_hook_post_COMMAND().
 *
 * Integrates with Features Update command
 */
function drush_provision_git_post_provision_features_update_all() {

  // provision-git-commit will handle the push.
  // The features of a site are in the code of its platform.
  if (drush_get_option('commit')) {
    // The form names a folder by default, and not every platform has it.
    _provision_git_commit(d()->platform->repo_path, d()->platform->repo_url, FALSE);
  }

  if (file_exists(d()->platform->repo_path . '/.git/config')) {
    _provision_git_show_status(d()->platform->repo_path);
  }
}
