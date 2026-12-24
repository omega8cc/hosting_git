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
      'files' => 'Optional: A list of files to commit.',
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
 * or BOA writes in a site's folder stays out, whatever the repository's own
 * .gitignore says: a new file, one the repository tracks already, one that was
 * named, and one staged before this task.
 *
 * @param string $git_path
 *   The top folder of the repository.
 * @param array $files
 *   The files and folders to commit, or none for all of them.
 *
 * @return bool
 *   FALSE when an error was set and nothing is to be committed.
 */
function _provision_git_stage($git_path, $files) {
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
    if (count($missing) == count($files)) {
      return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', dt('None of the named files is in the repository.'));
    }
  }

  // What was staged before is unstaged first: then it is new or changed like
  // the rest.
  $before = _provision_git_paths($git_path, 'git diff --cached --name-only --no-renames -z');
  if ($before === FALSE) {
    return FALSE;
  }
  $staged = array();
  foreach ($before as $file) {
    if (_provision_git_held($git_path, $file, $folders) !== '') {
      $staged[] = provision_git_quote($file);
    }
  }
  foreach (array_chunk($staged, 200) as $chunk) {
    if (!drush_shell_cd_and_exec($git_path, 'git --literal-pathspecs reset -q -- ' . implode(' ', $chunk))) {
      return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', implode("\n", drush_shell_exec_output()));
    }
  }

  $changed = _provision_git_paths($git_path, 'git --literal-pathspecs ls-files -z -m -d --' . $named);
  $unknown = _provision_git_paths($git_path, 'git --literal-pathspecs ls-files -z -o --exclude-standard --' . $named);
  if ($changed === FALSE || $unknown === FALSE) {
    return FALSE;
  }
  $add = array();
  $new = array();
  $tracked = array();
  $nested = array();
  foreach ($changed as $file) {
    $held = _provision_git_held($git_path, $file, $folders);
    if ($held !== '') {
      $tracked[$held] = $held;
    }
    else {
      $add[$file] = $file;
    }
  }
  foreach ($unknown as $file) {
    $held = _provision_git_held($git_path, $file, $folders);
    if ($held !== '') {
      $new[$held] = $held;
    }
    elseif (substr($file, -1) === '/') {
      // Git prints a folder only when it is a repository of its own.
      $nested[] = $file;
    }
    else {
      $add[$file] = $file;
    }
  }

  if ($new) {
    drush_log(dt('Left out of the commit, Aegir or BOA writes them: !files', array('!files' => _provision_git_some($new))), 'ok');
  }
  if ($tracked) {
    drush_log(dt('This repository tracks files that Aegir or BOA writes. Their changes stay out of the commit: !files', array('!files' => _provision_git_some($tracked))), 'warning');
  }
  if ($nested) {
    drush_log(dt('Left out of the commit, each is a repository of its own: !files', array('!files' => _provision_git_some($nested))), 'ok');
  }
  if (!$add) {
    if ($files) {
      drush_log(dt('Nothing to add: the named files are unchanged, or left out here or by .gitignore.'), 'ok');
    }
    return TRUE;
  }

  // The list goes through a file: it can be longer than a command may be.
  // Sorted, so that a file which became a folder is removed before its files
  // are added.
  sort($add, SORT_STRING);
  $list = drush_tempnam('provision_git_');
  if (file_put_contents($list, implode("\0", $add) . "\0") === FALSE) {
    return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', dt('Could not write the list of files to commit.'));
  }
  $output = provision_process('git update-index --add --remove --replace -z --stdin < ' . provision_git_quote($list), $git_path, dt('Adding files'), array(), TRUE, NULL, FALSE);
  if (!drush_get_context('provision_process_result')->isSuccessful()) {
    return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', $output ? $output : dt('Adding files failed.'));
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
 * The part of a changed path that stays out of a commit, or an empty string.
 *
 * Beside the names of provision_git_own_files() these are the links Aegir and
 * BOA make: a site's alias next to its folder, and services.yml.
 */
function _provision_git_held($git_path, $file, $folders) {
  $held = provision_git_held_part($file, $folders);
  if ($held === '' && is_link($git_path . '/' . $file)) {
    $target = (string) readlink($git_path . '/' . $file);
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
 */
function _provision_git_commit($git_path, $git_url) {
  if (empty($git_path) || !file_exists($git_path . '/.git/config')) {
    return drush_set_error('DRUSH_PROVISION_GIT_COMMIT_FAILED', dt('Git repository not found in: !path', array('!path' => $git_path)));
  }

  $files = json_decode(drush_get_option('files', '[]'), TRUE);
  $push = drush_get_option('push', FALSE);
  $name = drush_get_option('name', FALSE);
  $mail = drush_get_option('mail', FALSE);
  $hostmaster_uri = d('hostmaster')->uri;

  // If files were chosen, add those; if none, add everything.
  if (!_provision_git_stage($git_path, is_array($files) ? $files : array())) {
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
  provision_process('git status', $git_path, dt('Git Status'));

  // Git ends with an error when there is nothing to commit, so ask first.
  if (drush_shell_cd_and_exec($git_path, 'git diff --cached --quiet')) {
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
      provision_process('git status', $git_path, dt('Git Status'));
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
      // A docroot that is a link in the repository may lead out of it.
      if (d()->type == 'platform' && file_exists(d()->root) && !_provision_git_root_is_inside(realpath(d()->root), realpath($path))) {
        return drush_set_error('DRUSH_PROVISION_GIT_CLONE_FAILED', dt('The platform root !root leads out of its repository folder !path.', array('!root' => d()->root, '!path' => $path)));
      }
    }
    else {
      drush_log(dt("$context_type path ($path) already exist. Not cloning codebase."), 'notice');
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
    _provision_git_commit(d()->platform->repo_path, d()->platform->repo_url);
  }

  provision_process('git status', d()->platform->repo_path);
}
