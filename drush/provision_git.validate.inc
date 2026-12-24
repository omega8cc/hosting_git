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
 * What Aegir and BOA write in a platform and its sites: the one list of it.
 *
 * Paths inside the folder of a site, and inside the docroot of a platform; a
 * star stands for any part of one name. These hold the state of this server,
 * the names of its sites and their passwords among it, so a commit made by a
 * task never takes them (provision_git_held_part()).
 */
function provision_git_own_files() {
  return array(
    'site' => array(
      // Every site: its settings, uploads, database dump and search core.
      'settings.php',
      'local.settings.php',
      'civicrm.settings.php',
      'solr.php',
      'drushrc.php',
      'database.sql',
      'files',
      'private',
      // The INI files BOA keeps there, and its copy of the core's services
      // file.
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
      'libraries/*-fixed*.pid',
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
    ),
    'platform' => array(
      // The names and aliases of the sites on this server.
      'sites/sites.php',
      'sites/all/drush/drushrc.php',
      // The INI files BOA keeps there and the links to its shared modules.
      'sites/all/modules/boa_platform_control.ini',
      'sites/all/modules/default.boa_platform_control.ini',
      'modules/o_contrib*',
      'modules/.o_contrib*',
      // Marks of the scripts that set owners and permissions.
      'sites/all/libraries/*-fixed*.pid',
      'sites/all/permissions-fix*',
      'profiles/SA-CORE-2014-005-D7-fix.info',
      'profiles/core-permissions-update-fix.info',
    ),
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
  // A file on its way to one of these names, and the package the Drush lock
  // keeps a copy of.
  if (preg_match('#\.provision-(?:tmp|[0-9]+-[0-9]+)\z#', $file)
    || preg_match('#^(?:.*/)?vendor/psr/\._orig_[^/]+(?=/|\z)#', $file, $match)) {
    return isset($match[0]) ? $match[0] : $file;
  }
  static $names = array();
  foreach ($names ? array() : provision_git_own_files() as $type => $own) {
    $names[$type] = '(?:' . str_replace('\*', '[^/]*', implode('|', array_map('_provision_git_pattern', $own))) . ')(?=/|\z)';
  }
  foreach ($folders as $folder) {
    if ($folder === '') {
      $patterns = array($names['site']);
    }
    else {
      // No site lives in sites/all or sites/default.
      $patterns = array(
        preg_quote($folder, '#') . '/(?!(?:all|default)/)[^/]+/' . $names['site'],
        preg_quote(substr($folder, 0, -strlen('sites')), '#') . $names['platform'],
      );
    }
    foreach ($patterns as $pattern) {
      if (preg_match('#^' . $pattern . '#', $file, $match)) {
        return $match[0];
      }
    }
  }
  return '';
}

/**
 * One name of the list as part of a pattern.
 */
function _provision_git_pattern($name) {
  return preg_quote($name, '#');
}

/**
 * The files of a stored list, or of a text with one path a line.
 */
function provision_git_file_list($value) {
  $files = is_string($value) ? json_decode($value, TRUE) : $value;
  if (!is_array($files)) {
    $files = array_filter(array_map('trim', preg_split('/\r\n|\r|\n/', (string) $value)), 'strlen');
  }
  foreach ($files as $key => $file) {
    // As git prints a path: "./web//sites" is "web/sites".
    if (is_string($file) && $file !== '' && $file[0] !== '/') {
      $file = preg_replace('#/(?:\.?/)+#', '/', './' . $file);
      $files[$key] = $file === './' ? '.' : substr($file, 2);
    }
  }
  return array_values($files);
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
