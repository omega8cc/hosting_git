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
  _provision_git_update_git_meta_data();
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
  $left = array('site' => array(), 'other' => array(), 'held' => array(), 'aside' => array(), 'patched' => array(), 'tracked' => array());
  $staged = array();
  $merging = _provision_git_is_merging($git_path);
  foreach ($before as $change) {
    list($status, $file) = $change;
    list($why, $name) = _provision_git_left_out($git_path, $file, $folders, $taken, $status === 'A');
    if ($why === 'aside') {
      // Staged by "git add -A" while the lock is closed. Any other removal, and
      // every one of a merge, is meant.
      $unstage = $status === 'D' && basename($file) === 'drush' && !$merging;
    }
    elseif ($why === 'held' && $merging && $status === 'A' && basename($file) === 'development.services.yml') {
      $unstage = FALSE;
    }
    else {
      $unstage = $why !== '' && ($status !== 'D' || $why === 'other');
    }
    if ($unstage) {
      $staged[] = provision_git_quote($file);
      $left[$why === 'held' && $status !== 'A' ? 'tracked' : $why][$name] = $name;
    }
    elseif ($why === '' && $status === 'M' && _provision_git_is_patched($git_path, $file, 'HEAD')) {
      $staged[] = provision_git_quote($file);
      $left['patched'][$file] = $file;
    }
  }
  if ($staged && $merging) {
    // Taken out of an open merge, a change would count as merged and be lost.
    $names = array_merge($left['site'], $left['held'], $left['aside'], $left['patched'], $left['tracked'], $left['other'] ? array(dt('files of other sites')) : array());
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
    // A file is not changed by its mode alone: BOA sets the mode of every file
    // and takes the right to run it away, and the repository keeps its own.
    drush_shell_cd_and_exec($git_path, 'git -c core.fileMode=false update-index -q --refresh');
    $changed = _provision_git_paths($git_path, 'git -c core.fileMode=false --literal-pathspecs diff-files --name-status --no-renames --ignore-submodules=dirty -z --' . $named);
    $unknown = _provision_git_paths($git_path, 'git --literal-pathspecs ls-files -z -o --exclude-standard --' . $named);
    if ($changed === FALSE || $unknown === FALSE) {
      return FALSE;
    }
  }
  $add = array();
  $new = array();
  $solved = array();
  $remove = array();
  $nested = array();
  $closed = array();
  foreach (array_chunk($changed, 2) as $change) {
    list($status, $file) = $change;
    $path = $git_path . '/' . $file;
    list($why, $name) = _provision_git_left_out($git_path, $file, $folders, $taken);
    if ($why === 'aside' && $status === 'U') {
      // A conflict about a removal ends with it.
      $remove[$file] = $file;
    }
    elseif ($why !== '') {
      $left[$why === 'held' ? 'tracked' : $why][$name] = $name;
    }
    elseif ($status === 'M' && _provision_git_is_patched($git_path, $file, '')) {
      $left['patched'][$file] = $file;
    }
    // A file in conflict is taken as it lies there now, or as gone, also when
    // a folder took its place.
    elseif ($status === 'D' || ($status === 'U' && !is_link($path) && (!file_exists($path) || (is_dir($path) && !file_exists($path . '/.git'))))) {
      $remove[$file] = $file;
    }
    elseif ($status === 'U') {
      $solved[] = provision_git_quote($file);
    }
    elseif ($status === 'T') {
      // A link that became a file has the mode of the file.
      $new[$file] = $file;
    }
    else {
      $add[$file] = $file;
    }
  }
  foreach ($unknown as $file) {
    list($why, $name) = _provision_git_left_out($git_path, $file, $folders, $taken, TRUE);
    if ($why !== '') {
      $left[$why][$name] = $name;
    }
    elseif (_provision_git_is_patched($git_path, $file, '')) {
      $left['patched'][$file] = $file;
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
      $new[$file] = $file;
    }
  }

  if ($left['held']) {
    drush_log(dt('Left out of the commit, Aegir or BOA writes them: !files', array('!files' => _provision_git_some($left['held']))), 'ok');
  }
  if ($left['aside']) {
    drush_log(dt('Not taken for deleted, BOA has moved them on this server: !files. To remove one from the repository, commit that on the command line.', array('!files' => _provision_git_some($left['aside']))), 'ok');
  }
  if ($left['patched']) {
    drush_log(dt('Left out of the commit, only the lock of the local Drush has changed them: !files', array('!files' => _provision_git_some($left['patched']))), 'ok');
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
  if (!$add && !$new && !$solved && !$remove) {
    if ($files) {
      drush_log(dt('Nothing to add: the named files are unchanged, or left out here or by .gitignore.'), 'ok');
    }
    return TRUE;
  }

  // The mode of a file in conflict is known to "git add" alone.
  foreach (array_chunk($solved, 200) as $chunk) {
    if (!drush_shell_cd_and_exec($git_path, 'git -c core.fileMode=false --literal-pathspecs add -f -- ' . implode(' ', $chunk))) {
      return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', implode("\n", drush_shell_exec_output()));
    }
  }

  // Removals first: a file can become a folder, and a folder a file or a link.
  return _provision_git_index($git_path, '--force-remove', $remove, dt('Removing deleted files'))
    && _provision_git_index($git_path, '--add --remove --replace', $add, dt('Adding changed files'), '-c core.fileMode=false ')
    && _provision_git_index($git_path, '--add --remove --replace', $new, dt('Adding files'));
}

/**
 * Hand a list of files to "git update-index".
 */
function _provision_git_index($git_path, $options, $files, $label, $config = '') {
  if (!$files) {
    return TRUE;
  }
  // Through a file: the list can be longer than a command may be.
  $list = drush_tempnam('provision_git_');
  if (file_put_contents($list, implode("\0", $files) . "\0") === FALSE) {
    return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', dt('Could not write the list of files to commit.'));
  }
  $output = provision_process('git ' . $config . 'update-index ' . $options . ' -z --stdin < ' . provision_git_quote($list), $git_path, $label, array(), TRUE, NULL, FALSE);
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
  return (bool) provision_git_open_work($git_path . '/.git');
}

/**
 * Why a path stays out of a commit.
 *
 * @param array $taken
 *   What _provision_git_site_folders() found.
 * @param bool $new
 *   Whether the repository does not have the file yet.
 *
 * @return array
 *   One of 'other' for a file of another site, 'site' for one in a folder the
 *   repository has nothing of, 'held' for what Aegir or BOA writes, 'aside' for
 *   a file of the project that BOA has moved, or an empty string; and the name
 *   for the log.
 */
function _provision_git_left_out($git_path, $file, $folders, $taken, $new = FALSE) {
  $site = _provision_git_site_of($git_path, $file, $folders);
  $held = _provision_git_held($git_path, $file, $folders);
  // The name of a copy on its way into place is held whole, not as a site.
  if ($site !== '' && !isset($taken[$site]) && ($held !== $site || d()->type == 'site')) {
    if (d()->type == 'site') {
      return array('other', $file);
    }
    // Not an alias beside the folders, nor a site that is a repository of its
    // own: to name those would not bring them in.
    if (substr($file, -1) !== '/' && !in_array(dirname($file), $folders, TRUE)) {
      return array('site', $site);
    }
  }
  $path = $git_path . '/' . $file;
  if ($held !== '') {
    // Grav keeps an empty mark in the folders a new site starts without.
    return $new || basename($file) !== '.gitkeep' || file_exists($path) ? array('held', $held) : array('aside', $file);
  }
  if (!$new && !file_exists($path) && !is_link($path)) {
    // The lock of the codebase's own Drush gives its tool another name. The
    // folder of Drush itself is there as long as the project has it.
    if (preg_match('#(?:^|/)vendor/(?:bin|drush/drush)/drush\z#', $file)
      && (is_file(dirname($path) . '/.off-drush') || is_link(dirname($path) . '/.off-drush'))
      && is_dir(preg_replace('#/(?:bin|drush/drush)/drush\z#', '/drush', $path))) {
      return array('aside', $file);
    }
    // The nightly run gives each site its own copy of these two, for a week at
    // a time, and takes the one in the docroot away.
    if (in_array(basename($file), array('robots.txt', 'llms.txt'), TRUE)) {
      foreach ($folders as $folder) {
        if ($folder !== '' && $file === substr($folder, 0, -strlen('sites')) . basename($file) && is_dir($git_path . '/' . $folder)) {
          return array('aside', $file);
        }
      }
    }
  }
  // BOA puts core's own copy of this file back where a project has none.
  if ($new && basename($file) === 'development.services.yml' && in_array(dirname($file), $folders, TRUE)) {
    $core = $git_path . '/' . dirname(dirname($file)) . '/core/assets/scaffold/files/development.services.yml';
    if (is_file($core) && is_file($path) && md5_file($core) === md5_file($path)) {
      return array('held', $file);
    }
  }
  return array('', '');
}

/**
 * The lines BOA changes in place in files of the project, and what they were.
 *
 * Its lock of the codebase's own Drush patches a few files of Drupal 10 and
 * newer. Read from the patches themselves, which change line by line.
 *
 * @return array
 *   The end of the path of each file, and for each line BOA puts there the
 *   lines it can have replaced.
 */
function _provision_git_patches() {
  static $files = NULL;
  if ($files !== NULL) {
    return $files;
  }
  $files = array();
  $found = array_merge(glob('/data/conf/patches/drupal-*-aegir-*.patch') ?: array(), glob('/var/aegir/patches/drupal-*-aegir-*.patch') ?: array());
  foreach ($found as $patch) {
    $name = '';
    $old = array();
    foreach (is_readable($patch) ? file($patch, FILE_IGNORE_NEW_LINES) : array() as $line) {
      if (preg_match('#^\+\+\+ b/(\S+)#', $line, $match)) {
        // The patch for the console starts in the folder of Symfony.
        $name = strpos($match[1], 'core/') === 0 ? $match[1] : 'vendor/symfony/' . $match[1];
        $old = array();
      }
      elseif ($name !== '' && $line !== '' && $line[0] === '-' && strpos($line, '--- ') !== 0) {
        $old[] = substr($line, 1);
      }
      elseif ($name !== '' && $line !== '' && $line[0] === '+' && $old) {
        $files[$name][substr($line, 1)][] = array_shift($old);
      }
    }
  }
  return $files;
}

/**
 * The lines BOA can have put into a file, see _provision_git_patches().
 */
function _provision_git_patches_of($file) {
  foreach (_provision_git_patches() as $name => $lines) {
    if ($file === $name || substr($file, -strlen('/' . $name)) === '/' . $name) {
      return $lines;
    }
  }
  return array();
}

/**
 * A file as the index has it ('') or as a commit has it, in lines.
 */
function _provision_git_show($git_path, $file, $from) {
  $copy = drush_tempnam('provision_git_');
  if (!drush_shell_cd_and_exec($git_path, '{ git show ' . provision_git_quote($from . ':' . $file) . ' > ' . provision_git_quote($copy) . '; }')) {
    return array();
  }
  return file($copy, FILE_IGNORE_NEW_LINES);
}

/**
 * Whether a file differs from the repository by what BOA has done to it alone.
 *
 * An update of the same file is the project's and is committed.
 */
function _provision_git_is_patched($git_path, $file, $from) {
  // On a server with an older Drush 8 the package lies under a copy of Drush's
  // own, and the genuine one beside it.
  if (preg_match('#^((?:.*/)?vendor/psr)/log/#s', $file, $match) && function_exists('_provision_psr_log_detyped')) {
    $root = d()->type == 'platform' ? d()->root : d()->platform->root;
    return _provision_git_is_typed($root, 'core/lib/Drupal.php') && _provision_psr_log_detyped($git_path . '/' . $match[1] . '/log') === TRUE && _provision_psr_log_detyped($git_path . '/' . $match[1] . '/._orig_log') === FALSE;
  }
  $lines = _provision_git_patches_of($file);
  if (!$lines || !is_readable($git_path . '/' . $file) || !_provision_git_is_typed($git_path, $file)) {
    return FALSE;
  }
  $now = file($git_path . '/' . $file, FILE_IGNORE_NEW_LINES);
  $was = _provision_git_show($git_path, $file, $from);
  if (count($now) !== count($was)) {
    return FALSE;
  }
  $changed = 0;
  foreach ($now as $i => $line) {
    if ($line !== $was[$i]) {
      if (!isset($lines[$line]) || !in_array($was[$i], $lines[$line], TRUE)) {
        return FALSE;
      }
      $changed++;
    }
  }
  return $changed > 0;
}

/**
 * Whether a file belongs to code that has the types BOA takes out.
 *
 * Up to Drupal 9 and Symfony 4 the lines BOA puts in are the genuine ones, and
 * the lock patches nothing there. The file beside it tells, which the lock never
 * changes: StreamOutput.php for the console, the version for a file of core.
 *
 * @param $from
 *   Where to read: NULL for the disk, or as for _provision_git_show().
 */
function _provision_git_is_typed($path, $file, $from = NULL) {
  if (basename($file) === 'Output.php') {
    $beside = dirname($file) . '/StreamOutput.php';
    $sign = '#function doWrite\(string #';
  }
  else {
    $beside = preg_replace('#(^|/)core/(?:lib|modules)/.*#s', '$1core/lib/Drupal.php', $file);
    $sign = "#^\s*const VERSION = '[1-9][0-9]#";
  }
  if ($from !== NULL) {
    $lines = _provision_git_show($path, $beside, $from);
  }
  else {
    $lines = is_readable($path . '/' . $beside) ? file($path . '/' . $beside) : array();
  }
  return (bool) preg_grep($sign, $lines);
}

/**
 * Put back what BOA has moved or patched in a project, before a pull.
 *
 * A commit leaves these out, so git takes them for changes nobody has committed
 * and does not pull. A Verify and the nightly run make them again. While the
 * owner has changes of his own nothing is touched, and they stop the pull.
 */
function _provision_git_put_back($git_path) {
  $folders = _provision_git_sites_in($git_path);
  drush_shell_cd_and_exec($git_path, 'git -c core.fileMode=false update-index -q --refresh');
  $changed = _provision_git_paths($git_path, 'git -c core.fileMode=false diff-files --name-status --no-renames --ignore-submodules=dirty -z');
  $back = array();
  foreach (array_chunk($changed ? $changed : array(), 2) as $change) {
    list($why) = _provision_git_left_out($git_path, $change[1], $folders, array());
    if ($why !== 'aside' && ($why !== '' || !_provision_git_is_patched($git_path, $change[1], ''))) {
      return;
    }
    $back[] = $change[1];
  }
  if ($back && drush_shell_cd_and_exec($git_path, 'git --literal-pathspecs checkout -- ' . implode(' ', array_map('provision_git_quote', $back)))) {
    drush_log(dt('Put back for the pull, BOA had moved or changed them on this server: !files', array('!files' => _provision_git_some($back))), 'ok');
  }
}

/**
 * Warn when what is committed has lines of BOA's in it.
 *
 * From an update of such a file made while the lock was closed, a first commit
 * of the whole codebase, or a commit of an earlier release.
 */
function _provision_git_warn_patched($git_path) {
  $paths = '';
  foreach (array_keys(_provision_git_patches()) as $name) {
    $paths .= ' ' . provision_git_quote($name) . ' ' . provision_git_quote('*/' . $name);
  }
  $with = array();
  $files = $paths === '' ? array() : _provision_git_paths($git_path, 'git ls-files -z --' . $paths);
  foreach ($files ? $files : array() as $file) {
    if (array_intersect(_provision_git_show($git_path, $file, ''), array_keys(_provision_git_patches_of($file))) && _provision_git_is_typed($git_path, $file, '')) {
      $with[$file] = $file;
    }
  }
  if ($with) {
    drush_log(dt('The repository has lines that the lock of the local Drush puts into these files, and another copy of the project cannot run its Drush with them: !files. Run "Unlock Local Drush" on the platform, then commit again.', array('!files' => _provision_git_some($with))), 'warning');
  }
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
    provision_process('git -c core.fileMode=false status', $git_path, dt('Git Status'));
    return;
  }
  $taken = _provision_git_site_folders($git_path, array(), $folders, array());
  $shown = array();
  $lines = _provision_git_paths($git_path, 'git -c core.fileMode=false status --porcelain --no-renames -z');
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
 * BOA make: every one into the code BOA shares between the accounts, whatever
 * its name (js.php, o_contrib and, in a platform BOA built, the core), a site's
 * alias next to its folder, and services.yml; and Backdrop's example.sites.php,
 * which Verify copies from sites.php. A services.yml that is a file, or a link
 * inside the repository, is the owner's.
 */
function _provision_git_held($git_path, $file, $folders) {
  $held = provision_git_held_part($file, $folders);
  if ($held === '' && basename($file) === 'example.sites.php' && in_array(dirname($file), $folders, TRUE)
    && is_file($git_path . '/' . dirname(dirname($file)) . '/core/misc/backdrop.js')) {
    return $file;
  }
  // Ordinary words, held where the folder is of that kind.
  foreach ($held === '' ? array('grav' => 'system/defines.php', 'drupal7' => 'modules/system/system.module') : array() as $type => $sign) {
    $part = provision_git_held_part($file, $folders, array($type));
    if ($part !== '' && is_file($git_path . '/' . dirname($part) . '/' . $sign)) {
      return $part;
    }
  }
  if ($held === '' && is_link($git_path . '/' . $file)) {
    $target = (string) readlink($git_path . '/' . $file);
    if (preg_match('#^/data/(?:disk/)?all/#', $target)) {
      return $file;
    }
    foreach ($folders as $folder) {
      $site = $folder === '' ? '' : preg_quote($folder, '#') . '/[^/]+/';
      if (($folder !== '' && dirname($file) === $folder && strpos($target, '/') === FALSE)
        || (strpos($target, '/') === 0 && preg_match('#^' . $site . 'services\.yml\z#', $file))) {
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
  $names = _provision_git_names($git_path, $command);
  return $names !== FALSE ? $names : drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', dt("Git could not list the files.\n!errors", array('!errors' => implode("\n", drush_shell_exec_output()))));
}

/**
 * The same, or FALSE, for a list a task can do without.
 */
function _provision_git_names($git_path, $command) {
  // Through a file: the output of a command comes back as lines, and a line
  // loses the blanks at the end of a name. In braces, so that what git says
  // beside the list stays out of the file; BOA's websh runs no git in a
  // subshell.
  $list = drush_tempnam('provision_git_');
  if (!drush_shell_cd_and_exec($git_path, '{ ' . $command . ' > ' . provision_git_quote($list) . '; }')) {
    return FALSE;
  }
  $names = @file_get_contents($list);
  return $names === FALSE ? FALSE : array_filter(explode("\0", $names), 'strlen');
}

/**
 * Some names for one line of the log.
 */
function _provision_git_some($names) {
  $more = count($names) - 20;
  return implode(', ', array_map('_provision_git_plain', array_slice($names, 0, 20))) . ($more > 0 ? ' ' . dt('and @count more', array('@count' => $more)) : '');
}

/**
 * A text that is no UTF-8, with its odd bytes as Git writes them.
 *
 * Drush hands its whole answer to the panel as one JSON text, and that is empty
 * when a single name in it is no UTF-8.
 */
function _provision_git_plain($text) {
  return preg_match('//u', $text) ? $text : preg_replace_callback('/[\x80-\xff]/', function ($byte) {
    return sprintf('\\%03o', ord($byte[0]));
  }, $text);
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
  $why = _provision_git_commit_refusal($git_path, $git_url, drush_get_option('git_ref_known', d()->git_ref));
  if ($why !== '') {
    return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', $why);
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

  _provision_git_warn_patched($git_path);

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
    if (!_provision_git_can_push($git_url)) {
      drush_log(_provision_git_no_push_words(), 'warning');
      return;
    }
    _provision_git_push_branch($git_path);
    _provision_git_show_status($git_path);
  }
}

/**
 * Reset a repository that has folders Git cannot enter.
 *
 * The lock of a codebase's own Drush closes three. "git reset --hard" stops at the
 * first of them, with every file behind it as it was. What Git cannot see it
 * takes for unchanged here, so the folders stay closed and are not touched. Files
 * that were added and never committed are gone by then: Git deletes first.
 */
function _provision_git_reset_beside($git_path) {
  if (!drush_shell_cd_and_exec($git_path, 'git reset -q')) {
    return FALSE;
  }
  $changed = _provision_git_paths($git_path, 'git -c core.fileMode=false diff-files --name-only --ignore-submodules=dirty -z');
  if ($changed === FALSE) {
    return FALSE;
  }
  foreach (array_chunk($changed, 200) as $files) {
    if (!drush_shell_cd_and_exec($git_path, 'git --literal-pathspecs checkout -- ' . implode(' ', array_map('provision_git_quote', $files)))) {
      return FALSE;
    }
  }
  return TRUE;
}

/**
 * Implements the provision-git-reset command.
 */
function drush_provision_git_reset() {
  $repo_path = drush_get_option('repo_path');
  $target = d()->name;

  // Call git reset --hard which resets to the last pulled commit
  $done = drush_shell_cd_and_exec($repo_path, 'git reset --hard');
  $said = $done ? '' : implode("\n", drush_shell_exec_output());
  if (!$done && !_provision_git_reset_beside($repo_path)) {
    drush_log(dt("Git could not reset !path.\n!errors", array('!path' => $repo_path, '!errors' => $said)), 'warning');
  }
  else {
    drush_log($done ? dt('Git repository reset.') : dt('Git repository reset file by file, as Git could not do it whole: !why. What lies in a folder it cannot enter stayed as it is.', array(
      '!why' => preg_match('/^(?:fatal|error): (.+)$/m', $said, $match) ? $match[1] : trim($said),
    )), 'ok');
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
 * Implements drush_hook_post_COMMAND().
 *
 * No Verify follows an Install, and a site can be made from a tag.
 */
function drush_provision_git_post_provision_install() {
  if (d()->type === 'site' && d()->deploy_from_git) {
    _provision_git_update_git_meta_data();
  }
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
 * The first line of what a git command prints that has a certain form.
 *
 * What Git warns of comes in the same output, so a line is taken by its form.
 *
 * @return string
 *   The first group of the pattern, or an empty string.
 */
function _provision_git_answer($git_path, $command, $pattern) {
  if (drush_shell_cd_and_exec($git_path, $command)) {
    foreach (drush_shell_exec_output() as $line) {
      if (preg_match($pattern, trim($line), $match)) {
        return $match[1];
      }
    }
  }
  return '';
}

/**
 * Run a command with variables in the environment of that command alone.
 */
function _provision_git_exec_with($git_path, $command, $variables) {
  $before = array();
  foreach ($variables as $name => $value) {
    $before[$name] = getenv($name);
    putenv("$name=$value");
  }
  $done = drush_shell_cd_and_exec($git_path, $command);
  foreach ($before as $name => $value) {
    putenv($value === FALSE ? $name : "$name=$value");
  }
  return $done;
}

/**
 * Who puts the commits of this server on top of pulled code, where Git knows
 * nobody.
 *
 * What was committed here and not pushed is made anew by a pull, and Git wants a
 * name for who does that. An account of BOA has none.
 *
 * @return array
 *   Variables for the environment of the pull, empty when it needs none. Not for
 *   a command line: whoever may push has written what stands in a commit.
 */
function _provision_git_committer($git_path) {
  if (drush_shell_cd_and_exec($git_path, 'git var GIT_COMMITTER_IDENT')
    || !drush_shell_cd_and_exec($git_path, "git log -1 --format='name %cn%nmail %ce' '@{upstream}..HEAD' --")) {
    return array();
  }
  $last = array();
  foreach (drush_shell_exec_output() as $line) {
    // A blank at the end of a line does not come through.
    if (preg_match('/^(name|mail) ?(.*)\z/s', $line, $match)) {
      $last[$match[1]] = $match[2];
    }
  }
  if (!isset($last['name'], $last['mail'])) {
    // Every commit is in the repository: none is made anew.
    return array();
  }
  $who = array('GIT_COMMITTER_NAME' => $last['name'], 'GIT_COMMITTER_EMAIL' => $last['mail']);
  if (!_provision_git_exec_with($git_path, 'git var GIT_COMMITTER_IDENT', $who)) {
    // Empty, or of signs alone that Git takes out of a name.
    $who = array('GIT_COMMITTER_NAME' => 'Aegir', 'GIT_COMMITTER_EMAIL' => 'aegir@' . d('hostmaster')->uri);
  }
  return $who;
}

/**
 * Where the code of a repository stands.
 *
 * @param string $git_path
 *   The top folder of the repository.
 * @param string $name
 *   The tag that was just checked out, or the name the panel has. Several tags
 *   can stand on one commit, and Git does not keep which of them was meant.
 *
 * @return array
 *   What it is, 'branch', 'tag' or 'commit', and its name; for a commit without
 *   a tag the first figures of its number. Two empty strings while a rebase is
 *   open, as Git then stands on no branch for a time, and when Git gives no
 *   answer.
 */
function _provision_git_where($git_path, $name = '') {
  if (file_exists($git_path . '/.git/rebase-merge') || file_exists($git_path . '/.git/rebase-apply')) {
    return array('', '');
  }
  // The full name: a tag can have the same one.
  $branch = _provision_git_answer($git_path, 'git symbolic-ref -q HEAD', '#^refs/heads/(\S+)\z#');
  if ($branch !== '') {
    return array('branch', $branch);
  }
  $number = '/^([0-9a-f]{40,64})\z/';
  $head = _provision_git_answer($git_path, 'git rev-parse -q --verify HEAD', $number);
  if ($head === '') {
    return array('', '');
  }
  // A person may have typed tags/v1.
  $name = is_string($name) ? preg_replace('#^(?:refs/)?tags/#', '', $name) : '';
  if ($name !== '' && provision_git_ref_is_valid($name)
    && _provision_git_answer($git_path, 'git rev-parse -q --verify ' . provision_git_quote('refs/tags/' . $name . '^{commit}'), $number) === $head) {
    return array('tag', $name);
  }
  $tag = _provision_git_answer($git_path, 'git describe --tags --exact-match', '/^(\S+)\z/');
  return $tag !== '' ? array('tag', $tag) : array('commit', substr($head, 0, 10));
}

/**
 * That something is open in a repository, and how it is ended.
 *
 * @param array $open
 *   What provision_git_open_work() found.
 * @param string $kept
 *   What the task has left as it was.
 */
function _provision_git_open_words($open, $kept) {
  return dt('A !kind is open in this repository.', array('!kind' => $open[0])) . ' ' . $kept . ' '
    . dt('Finish it on the command line, or undo it there with "!undo". Do not start a new branch now: that would leave it half way.', array('!undo' => $open[1]));
}

/**
 * Whether the panel can push to an address: not over http without a password,
 * where Git would wait for one.
 */
function _provision_git_can_push($git_url) {
  $url = parse_url((string) $git_url);
  $scheme = isset($url['scheme']) ? $url['scheme'] : '';
  return !in_array($scheme, array('http', 'https'), TRUE) || !empty($url['pass']);
}

/**
 * Why nothing can be committed where the code stands, or an empty string.
 *
 * A commit on no branch is on nothing that is kept, and it can never be pushed.
 *
 * @param string $git_path
 *   The top folder of the repository.
 * @param string $git_url
 *   The address it is pushed to.
 * @param string $name
 *   The name the panel has for where the code stands.
 * @param string $platform
 *   The name of the platform, when the task runs on a site and commits in the
 *   repository of its platform before it has changed anything.
 */
function _provision_git_commit_refusal($git_path, $git_url, $name, $platform = '') {
  if (_provision_git_answer($git_path, 'git symbolic-ref -q HEAD', '#^refs/heads/(\S+)\z#') !== '') {
    return '';
  }
  $kept = $platform === '' ? dt('Nothing was committed, and your files are as they were.') : dt('Nothing was updated.');
  if ($open = provision_git_open_work($git_path . '/.git')) {
    return _provision_git_open_words($open, $kept);
  }
  list($type, $ref) = _provision_git_where($git_path, $name);
  if ($type === '') {
    return '';
  }
  $code = $platform === '' ? dt('The code') : dt('The code of the platform !name', array('!name' => $platform));
  $words = $type === 'tag' ? dt('!code stands on the tag !ref and on no branch', array('!code' => $code, '!ref' => $ref))
    : dt('!code stands on the commit !ref, which has no tag, and on no branch', array('!code' => $code, '!ref' => $ref));
  $words .= ': ' . dt('a commit here would belong to nothing and could not be pushed.') . ' ' . $kept . ' '
    . ($platform === '' ? dt('Run Git checkout first') : dt('Run Git checkout on the platform first')) . ': ';
  if (_provision_git_can_push($git_url)) {
    $words .= dt('type a new name, check "Create a new branch." and "Push the new branch.", and leave "Run git reset --hard before checkout?" unchecked, as it throws your changes away. Then run this task again.');
  }
  else {
    $words .= dt('type a new name, check "Create a new branch.", and leave "Push the new branch." and "Run git reset --hard before checkout?" unchecked: the second throws your changes away. Then run this task again.')
      . ' ' . _provision_git_no_push_words();
  }
  return $words;
}

/**
 * What to do when the panel cannot push to the address of a repository.
 */
function _provision_git_no_push_words() {
  return dt('The panel cannot push to this repository: its address starts with http and has no password in it. Use its SSH address, or push from a shell.');
}

/**
 * The commit a branch has in a repository elsewhere.
 *
 * @return string|bool
 *   Its number, an empty string when there is no such branch, or FALSE when the
 *   repository did not answer: drush_shell_exec_output() has why.
 */
function _provision_git_remote_commit($git_path, $remote, $ref, $variables = array()) {
  // Without a line for it, it is not there: this ends well either way.
  if (!_provision_git_exec_with($git_path, 'git ls-remote -- ' . provision_git_quote($remote) . ' ' . provision_git_quote($ref), $variables)) {
    return FALSE;
  }
  foreach (drush_shell_exec_output() as $line) {
    if (preg_match('/^([0-9a-f]{40,64})\s+(\S+)\z/', trim($line), $match) && $match[2] === $ref) {
      return $match[1];
    }
  }
  return '';
}

/**
 * Push the branch the code stands on.
 *
 * One with a counterpart goes by a plain "git push", as Git is set up. One
 * without is made in the repository under its own name, when there is none of
 * that name yet: somebody else's is never moved.
 *
 * @param bool $can
 *   FALSE when the address has no password in it. The account's Git may have a
 *   way in of its own, so it is tried once, and Git is told not to wait for
 *   somebody who types. That it did not work is then no error.
 */
function _provision_git_push_branch($git_path, $can = TRUE) {
  $variables = $can ? array() : array('GIT_TERMINAL_PROMPT' => '0');
  $branch = _provision_git_answer($git_path, 'git symbolic-ref -q HEAD', '#^refs/heads/(\S+)\z#');
  $set = $branch === '';
  foreach (array("branch.$branch.merge", "branch.$branch.pushRemote", 'remote.pushDefault') as $name) {
    $set = $set || _provision_git_answer($git_path, 'git config --get ' . provision_git_quote($name), '/^(.+)\z/') !== '';
  }
  if ($set || _provision_git_answer($git_path, 'git config --get remote.origin.url', '/^(.+)\z/') === '') {
    _provision_git_push($git_path, 'git push', $can, $variables);
    return;
  }

  $ref = "refs/heads/$branch";
  $there = _provision_git_remote_commit($git_path, 'origin', $ref, $variables);
  if ($there === FALSE && !$can) {
    drush_log(_provision_git_no_push_words() . "\n" . implode("\n", drush_shell_exec_output()), 'warning');
    return;
  }
  if ($there === FALSE) {
    drush_set_error('DRUSH_PROVISION_GIT_PUSH_FAILED', dt("The repository did not answer, so nothing was pushed. The branch !branch and its commits are on this server.\n!errors", array('!branch' => $branch, '!errors' => implode("\n", drush_shell_exec_output()))));
    return;
  }
  if ($there !== '' && $there !== _provision_git_answer($git_path, 'git rev-parse -q --verify HEAD', '/^([0-9a-f]{40,64})\z/')) {
    drush_set_error('DRUSH_PROVISION_GIT_PUSH_FAILED', dt('The repository has a branch !branch already, on another commit, and the one on this server does not follow it. Nothing was pushed, and your commits are on this server. Run Git checkout with another name, with "Create a new branch." and "Push the new branch." checked and "Run git reset --hard before checkout?" unchecked, as it throws your changes away.', array('!branch' => $branch)));
    return;
  }
  drush_log($there === '' ? dt('The branch !branch is not in the repository yet: it is made there.', array('!branch' => $branch)) : dt('The branch !branch is in the repository already, on this commit: the one on this server follows it from now on.', array('!branch' => $branch)), 'ok');
  // By its full name: a tag can have the same one.
  _provision_git_push($git_path, 'git push --set-upstream origin ' . provision_git_quote($ref), $can, $variables);
}

/**
 * One push. Where the panel has no way in it is known of, a failure is a warning.
 */
function _provision_git_push($git_path, $command, $can, $variables) {
  $said = provision_process($command, $git_path, 'Pushing code to remote repository...', $variables, TRUE, NULL, $can);
  if (!$can && !drush_get_context('provision_process_result')->isSuccessful()) {
    drush_log(_provision_git_no_push_words() . "\n" . $said, 'warning');
  }
}

/**
 * Update the drush context with the git_url, the current git_ref and its kind.
 *
 * @param string $name
 *   The tag this task has checked out, when it did.
 */
function _provision_git_update_git_meta_data($name = '') {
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
      drush_set_option('git_ref_type', '');
      return;
    }

    if (drush_shell_cd_and_exec($repo_path, 'git config --local --get remote.origin.url')) {
      $repo_url = implode("\n", drush_shell_exec_output());
      drush_set_option('repo_url', $repo_url);
    }
    // The branch first: its newest commit may have a tag, and a pull or a call
    // from the Git host follows the branch. On a tag there is no branch.
    list($type, $git_ref) = _provision_git_where($repo_path, $name !== '' ? $name : drush_get_option('git_ref_known', d()->git_ref));
    if ($type !== '') {
      drush_set_option('git_ref_type', $type);
      // On a commit without a tag the name stays the last one: a new clone of
      // the code needs a name that Git can clone.
      if ($type !== 'commit') {
        drush_set_option('git_ref', $git_ref);
      }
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
 * Implements drush_hook_COMMAND_validate().
 *
 * Before a feature is written into the code of the platform: afterwards the
 * commit could only be refused.
 */
function drush_provision_git_provision_features_update_all_validate() {
  if (d()->type === 'site' && drush_get_option('commit') && file_exists(d()->platform->repo_path . '/.git/config')) {
    $platform = preg_replace('/^@(?:platform_)?/', '', d()->platform->name);
    $why = _provision_git_commit_refusal(d()->platform->repo_path, d()->platform->repo_url, d()->platform->git_ref, $platform);
    if ($why !== '') {
      return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', $why);
    }
  }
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
