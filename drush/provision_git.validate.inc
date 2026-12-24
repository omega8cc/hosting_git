<?php

/**
 * @file
 * What a Git name, a docroot and a repository address may be.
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
 * One value as one shell argument.
 *
 * Not escapeshellarg(): in the C locale it drops every byte above 127, so a
 * file or a branch with an accent in its name would become another name.
 */
function provision_git_quote($value) {
  return "'" . str_replace("'", "'\\''", str_replace("\0", '', (string) $value)) . "'";
}
