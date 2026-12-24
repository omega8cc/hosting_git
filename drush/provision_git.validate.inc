<?php

/**
 * @file
 * What a Git name, a docroot and a repository address may be, and which files
 * of a site's folder never go into a commit.
 *
 * Read by the panel's forms and by the Drush commands alike, so both give the
 * same answer. Plain functions only: no Drupal or Drush call belongs here.
 */

/**
 * Whether a value can be the name of a branch, a tag or a commit.
 *
 * The rules of git check-ref-format, plus two of our own: a name that starts
 * with a dash is an option to every git command, and the characters a shell
 * reads are refused although every command quotes its values.
 */
function provision_git_ref_is_valid($name) {
  if (!is_string($name) || $name === '' || $name === '@' || $name[0] === '-' || strlen($name) > 250) {
    return FALSE;
  }
  if (preg_match('/[\x00-\x20\x7f~^:?*\[\\\\<>|&;()\'"`$]|\.\.|@\{/', $name) || substr($name, -1) === '.') {
    return FALSE;
  }
  foreach (explode('/', $name) as $part) {
    if ($part === '' || $part[0] === '.' || substr($part, -5) === '.lock') {
      return FALSE;
    }
  }
  return TRUE;
}

/**
 * Whether a value names a folder inside a repository.
 */
function provision_git_docroot_is_valid($docroot) {
  if (!is_string($docroot) || preg_match('/[\x00-\x1f\x7f<>|&*?;!()\'"\\\\`${}]/', $docroot)) {
    return FALSE;
  }
  $docroot = trim($docroot, '/');
  return $docroot !== '' && $docroot[0] !== '-' && !in_array('..', explode('/', $docroot), TRUE);
}

/**
 * Whether a value can be handed to git as a repository address.
 */
function provision_git_url_is_valid($url) {
  return is_string($url) && $url !== '' && $url[0] !== '-' && !preg_match('/[\x00-\x1f\x7f]/', $url);
}

/**
 * Whether a value names something inside the folder it is relative to.
 */
function provision_git_file_is_valid($file) {
  return is_string($file) && $file !== '' && $file[0] !== '/' && strpos($file, "\0") === FALSE
    && !in_array('..', explode('/', $file), TRUE);
}

/**
 * What Aegir and BOA write in a site's folder: the one list of it.
 *
 * Names inside the folder of a site; a star stands for one folder. These hold
 * the site's own state on this server, its passwords among them, so a commit
 * made by a task never takes them (provision_git_held_part()).
 */
function provision_git_own_files() {
  return array(
    // Every site: its settings, uploads, database dump and search core.
    'settings.php',
    'local.settings.php',
    'civicrm.settings.php',
    'solr.php',
    'drushrc.php',
    'database.sql',
    'files',
    'private',
    // The INI files BOA keeps there, and its copy of the core's services file.
    'modules/boa_site_control.ini',
    'modules/default.boa_site_control.ini',
    'modules/default.services.yml',
    // Modules an upgrade set aside.
    'modules-d6d7-quarantine',
    'modules-preupgrade-quarantine',
    // Marks of provision and of the nightly run.
    '.redisOff',
    '.redisOn',
    '.llms-fetched.md5',
    '.llms-seed.checked',
    // Grav: the environment, the marks of a copy, accounts and secrets.
    '.env',
    '.boa-copy',
    '.boa-store',
    '.upgrading',
    'tmp',
    'user/accounts',
    'user/config/versions.yaml',
    'user/config/security-private.php',
    'user/config/plugins/api-private.php',
    'user/*/config/security-private.php',
    'user/*/config/plugins/api-private.php',
    'user/env/*/config/security-private.php',
    'user/env/*/config/plugins/api-private.php',
    // Textpattern: what comes from the shared core.
    'admin/vendors',
    'admin/admin-themes',
    'admin/preview.css',
    'admin/textpattern.css',
    'admin/textpattern.js',
    'public/css.php',
    'public/files',
  );
}

/**
 * The part of a file's path that Aegir or BOA writes, or an empty string.
 *
 * @param string $file
 *   A path inside a repository, as git prints it.
 * @param array $folders
 *   Where sites are in that repository: an empty string when the repository
 *   is the folder of one site, else the folder that holds the site folders,
 *   such as 'web/sites'.
 */
function provision_git_held_part($file, $folders) {
  $names = array();
  foreach (provision_git_own_files() as $own) {
    $names[] = str_replace('\*', '[^/]+', preg_quote($own, '#'));
  }
  foreach ($folders as $folder) {
    // No site lives in sites/all or sites/default.
    $site = $folder === '' ? '' : preg_quote($folder, '#') . '/(?!(?:all|default)/)[^/]+/';
    if (preg_match('#^' . $site . '(?:' . implode('|', $names) . ')(?=/|\z)#', $file, $match)) {
      return $match[0];
    }
  }
  return '';
}

/**
 * One value as one shell argument.
 *
 * Not escapeshellarg(): in the C locale it drops every byte above 127, so a
 * file or a branch with an accent in its name would become another name.
 */
function provision_git_quote($value) {
  return "'" . str_replace("'", "'\\''", str_replace("\0", '', (string) $value)) . "'";
}
