<?php

/**
 * What the panel's pull calls itself in Git's reflog, so that its own rebase is
 * known from a person's. Each pull puts a number of its own behind it.
 */
define('PROVISION_GIT_PULL_ACTION', 'panel Git pull');

/**
 * Where a pull that failed keeps which commits it was about, in the .git folder.
 */
define('PROVISION_GIT_PULL_MET', 'panel-pull-met.json');

/**
 * How long an automatic pull does not try the same two commits again, in seconds.
 */
define('PROVISION_GIT_PULL_REST', 3600);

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
      'automatic' => 'No person has asked for this pull: it takes a rest where the last one has failed, and ends no rebase an older one has left open.',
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
 *
 * In this order:
 * 1. what was open before: only what an older pull has left is ended, and only for
 *    a person who asks with "Force";
 * 2. whether the pull can work, asked before anything is reset;
 * 3. whether the same two commits have met before, or have failed within the hour;
 * 4. the reset, or what BOA had changed put back;
 * 5. where the code stands then, and what lies outside Git;
 * 6. the pull, with a name for Git and words of its own in the reflog;
 * 7. when it stopped: the rebase of this very pull undone, and nothing else that
 *    is open; a look, what met kept, the words.
 */
function drush_provision_git_pull() {
  $repo_path = drush_get_option('repo_path');
  $target = d()->name;
  $force = drush_get_option('reset') == TRUE;

  $before = provision_git_open_work($repo_path . '/.git');
  $freed = FALSE;
  if ($before && $before[0] === 'rebase' && $force && !drush_get_option('automatic')) {
    $why = _provision_git_pull_free($repo_path, $before);
    $freed = $why === '';
    $before = $freed ? array() : $before;
  }
  else {
    $why = $before ? _provision_git_pull_open_refusal($repo_path, $before) : _provision_git_pull_refusal($repo_path);
  }
  if (!$before && !$freed && $why === '') {
    $why = _provision_git_pull_met_before($repo_path);
  }
  if ($why !== '') {
    drush_set_error('DRUSH_PROVISION_GIT_PULL_FAILED', $why);
    _provision_git_update_git_meta_data();
    return;
  }

  $given = _provision_git_stand($repo_path);
  // Only git reset --hard if option says so.
  if ($force) {
    provision_backend_invoke($target, 'provision-git-reset');
  }
  else {
    _provision_git_put_back($repo_path);
  }

  $was = _provision_git_stand($repo_path);
  // What BOA had changed is Git's again from here on. The panel's Verify makes it
  // anew, and this tells it to when the pull fails.
  if (array_diff($given['differ'], $was['differ'])) {
    drush_set_option('git_pull_touched', 1);
  }
  // Before the pull: Git learns only then what the pushed code brings, and writes
  // over what it is told to ignore.
  $was['outside'] = _provision_git_names($repo_path, 'git ls-files --others --directory -z');
  $action = PROVISION_GIT_PULL_ACTION . ' ' . uniqid();
  // Execute git pull --rebase
  // @TODO: make rebase optional as well??  Haven't thought this through yet.
  // The mode of a file is BOA's on this server, not a change of the owner's.
  if (_provision_git_exec_with($repo_path, 'git -c core.fileMode=false pull --rebase', array('GIT_REFLOG_ACTION' => $action) + _provision_git_committer($repo_path))) {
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
    $said = implode("\n", drush_shell_exec_output());
    $words = '';
    $open = provision_git_open_work($repo_path . '/.git');
    if ($before) {
      $words = _provision_git_open_way_out($repo_path, $before);
    }
    elseif ($open && _provision_git_pull_began($repo_path, $open, $was, $action)) {
      $words = _provision_git_pull_undo($repo_path, $was, $force);
      // Git's advice is for the rebase it left open, with an abort in it.
      $said = preg_replace('/^hint:.*\n?/m', '', $said);
      if ($freed) {
        $words = dt('An older pull had stopped half way here, and the site showed the pushed code of that day. It runs the commit of this server again, and no longer that code.') . "\n" . $words;
      }
    }
    elseif ($open) {
      $words = dt('What is open in this repository was not there before the pull. It was left alone, as Git does not show it to be the rebase of this pull.') . ' ' . _provision_git_open_way_out($repo_path, $open);
    }
    elseif ($was['branch'] !== '' && ($follows = _provision_git_follows($repo_path, $was['branch'])) && _provision_git_remote_commit($repo_path, $follows[0], $follows[1]) === '') {
      $words = _provision_git_gone_words($was['branch'], $follows[1]);
    }
    else {
      $words = _provision_git_pull_written($repo_path, $was, $said);
    }
    if (!$before && !$open && drush_get_option('git_pull_touched')) {
      _provision_git_pull_keep($repo_path, $was, _provision_git_answer($repo_path, "git rev-parse -q --verify '@{upstream}'", '/^([0-9a-f]{40,64})\z/'));
    }
    drush_set_error('DRUSH_PROVISION_GIT_PULL_FAILED', _provision_git_plain(($words === '' ? '' : $words . "\n") . dt("Git pull failed in !path.\nThe specific errors are below:\n!errors", array('!path' => $repo_path, '!errors' => $said))));
  }
  _provision_git_update_git_meta_data();
}

/**
 * Where the code stands before a pull, and which files differ from its commit.
 */
function _provision_git_stand($git_path) {
  drush_shell_cd_and_exec($git_path, 'git -c core.fileMode=false update-index -q --refresh');
  $differ = drush_shell_cd_and_exec($git_path, 'git -c core.fileMode=false -c core.quotePath=false diff-index --name-only HEAD --') ? drush_shell_exec_output() : array();
  return array(
    'branch' => _provision_git_answer($git_path, 'git symbolic-ref -q HEAD', '#^refs/heads/(\S+)\z#'),
    'commit' => _provision_git_answer($git_path, 'git rev-parse -q --verify HEAD', '/^([0-9a-f]{40,64})\z/'),
    'differ' => $differ,
  );
}

/**
 * Who began the rebase that is open: 'panel', 'pull' for one that reads like a
 * pull of the panel before it had words of its own, 'person', or an empty string
 * when Git has kept no line of it.
 */
function _provision_git_rebase_of($git_path) {
  foreach (array('rebase-merge', 'rebase-apply') as $folder) {
    $owner = @fileowner("$git_path/.git/$folder");
    if ($owner !== FALSE && function_exists('posix_geteuid') && $owner !== posix_geteuid()) {
      return 'person';
    }
  }
  // Up to the first colon: the first line of a commit stands behind it.
  $start = _provision_git_answer($git_path, 'git reflog show --format=%gs HEAD --', '/^([^:]*\(start\)):/');
  if ($start === '' || $start === 'pull --rebase (start)') {
    return $start === '' ? '' : 'pull';
  }
  return preg_match('/^' . PROVISION_GIT_PULL_ACTION . ' \S+ \(start\)\z/', $start) ? 'panel' : 'person';
}

/**
 * Whether what is open is the rebase this very pull began.
 *
 * A person can have opened something while the repository was asked.
 */
function _provision_git_pull_began($git_path, $open, $was, $action) {
  return $open[0] === 'rebase' && $was['commit'] !== ''
    && _provision_git_rebase_part($git_path, 'orig-head') === $was['commit']
    && _provision_git_rebase_part($git_path, 'head-name') === 'refs/heads/' . $was['branch']
    && _provision_git_answer($git_path, 'git reflog show --format=%gs HEAD --', '/^(' . preg_quote($action, '/') . ' \(start\)):/') !== '';
}

/**
 * End the rebase that an older pull of the panel has left open.
 *
 * Only where nothing was done in it since that pull stopped: to undo it would
 * take away what somebody has made there, or put on the branch.
 *
 * @return string
 *   Why it was not ended, or an empty string when the code is on its branch.
 */
function _provision_git_pull_free($git_path, $open) {
  $kept = ' ' . dt('Nothing was changed.');
  $from = array(
    'branch' => preg_replace('#^refs/heads/#', '', _provision_git_rebase_part($git_path, 'head-name')),
    'commit' => _provision_git_rebase_part($git_path, 'orig-head'),
  );
  $by = _provision_git_rebase_of($git_path);
  if (!in_array($by, array('panel', 'pull'), TRUE)) {
    return ($by === '' ? dt('A rebase is open in this repository, and Git has kept no log of who began it.') : dt('A rebase is open in this repository, and it was not begun by a pull of the panel.')) . $kept . "\n" . _provision_git_open_way_out($git_path, $open);
  }
  $lines = drush_shell_cd_and_exec($git_path, 'git reflog show --format=%gs HEAD --') ? drush_shell_exec_output() : array();
  $since = array();
  foreach ($lines as $line) {
    if (preg_match('/^[^:]*\(start\):/', $line)) {
      break;
    }
    $since[] = $line;
  }
  if (_provision_git_answer($git_path, 'git symbolic-ref -q HEAD', '#^(refs/heads/\S+)\z#') !== '' || preg_grep('/^(?:' . PROVISION_GIT_PULL_ACTION . ' \S+|pull --rebase) \(pick\):/', $since, PREG_GREP_INVERT)
    || $from['commit'] === '' || _provision_git_answer($git_path, 'git rev-parse -q --verify ' . provision_git_quote('refs/heads/' . $from['branch']), '/^([0-9a-f]{40,64})\z/') !== $from['commit']) {
    return dt('A pull has stopped half way in this repository, and something was done there since, so this task does not undo it.') . $kept . "\n" . _provision_git_open_way_out($git_path, $open);
  }
  $follows = _provision_git_follows($git_path, $from['branch']);
  $there = $follows ? _provision_git_remote_commit($git_path, $follows[0], $follows[1]) : '';
  if ($there === FALSE) {
    return dt('The repository did not answer, so the pull that has stopped half way here was not undone.') . $kept . "\n" . implode("\n", drush_shell_exec_output());
  }
  if ($there === '') {
    return dt('A pull has stopped half way here, and its branch !branch follows none that the repository has.', array('!branch' => $from['branch'])) . $kept . "\n" . _provision_git_open_way_out($git_path, $open);
  }
  provision_backend_invoke(d()->name, 'provision-git-reset');
  drush_set_option('git_pull_touched', 1);
  $theirs = _provision_git_rebase_part($git_path, 'onto');
  $why = _provision_git_undo_rebase($git_path, $from);
  if ($why !== '') {
    return dt('A pull has stopped half way in !path, and this task did not bring it back whole.', array('!path' => $git_path)) . ' ' . $why;
  }
  // Nobody has noted what lay outside Git before that pull. Git writes only over
  // what it is told to ignore, so these are the files the undo has taken away.
  $ignored = preg_match('/^[0-9a-f]{40,64}\z/', $theirs) ? _provision_git_names($git_path, 'git diff --name-only --no-renames --diff-filter=A -z ' . $from['commit'] . ' ' . $theirs . ' --') : FALSE;
  if ($ignored) {
    $list = drush_tempnam('provision_git_');
    file_put_contents($list, implode("\0", $ignored) . "\0");
    $ignored = _provision_git_names($git_path, 'git check-ignore --no-index -z --stdin < ' . provision_git_quote($list));
    // That none is ignored is no success for Git, and says nothing.
    $ignored = $ignored === FALSE && !drush_shell_exec_output() ? array() : $ignored;
  }
  drush_log(dt('A pull that had stopped half way here was undone: the code is on the branch !branch again.', array('!branch' => $from['branch'])) . _provision_git_outside_words($git_path, $ignored, $theirs), 'ok');
  return '';
}

/**
 * Why a pull leaves a repository alone where something is open, or an empty
 * string. A pull over an open merge can work.
 */
function _provision_git_pull_open_refusal($git_path, $open) {
  if ($open[0] === 'series of patches' || ($open[0] === 'rebase' && _provision_git_rebase_of($git_path) === 'person')) {
    return dt('A !kind is open in this repository, and it was not begun by a pull of the panel, so there is nothing to pull.', array('!kind' => $open[0])) . ' ' . dt('Nothing was changed.') . "\n" . _provision_git_open_way_out($git_path, $open);
  }
  return '';
}

/**
 * How somebody ends what is open, on the command line.
 */
function _provision_git_open_way_out($git_path, $open) {
  $words = dt('In !path a !kind is open.', array('!path' => $git_path, '!kind' => $open[0])) . ' ';
  if ($open[0] === 'rebase' && _provision_git_answer($git_path, 'git symbolic-ref -q HEAD', '#^(refs/heads/\S+)\z#') !== '') {
    // The branch was checked out again since: to undo the rebase would set it
    // back to where that began.
    return $words . dt('The code is on a branch again: "git rebase --quit" ends it there and moves nothing.');
  }
  if ($lost = _provision_git_lost_commits($git_path, $git_path . '/.git', '')) {
    $words .= dt('Commits stand there that are on no branch, on no tag and not in the repository: !count. The command "git branch a-new-name" keeps them.', array('!count' => $lost)) . ' ';
  }
  return $words . dt('Finish it on the command line, or undo it there with "!undo".', array('!undo' => $open[1]));
}

/**
 * What Git has noted of the open rebase, by the name of the note.
 */
function _provision_git_rebase_part($git_path, $name) {
  foreach (array('rebase-merge', 'rebase-apply') as $folder) {
    $file = "$git_path/.git/$folder/$name";
    if (is_file($file)) {
      return trim((string) file_get_contents($file));
    }
  }
  return '';
}

/**
 * Undo the rebase this pull began, and say what stopped it.
 */
function _provision_git_pull_undo($git_path, $was, $force) {
  // The files that went and came have the modes Git gives.
  drush_set_option('git_pull_touched', 1);
  $number = '/^([0-9a-f]{40,64})\z/';
  $files = _provision_git_paths($git_path, 'git diff --name-only --diff-filter=U -z');
  $files = $files ? array_values(array_unique($files)) : array();
  $commit = _provision_git_answer($git_path, 'git rev-parse -q --verify REBASE_HEAD', $number);
  $theirs = _provision_git_rebase_part($git_path, 'onto');

  $aside = FALSE;
  $outside = _provision_git_pull_outside($git_path, $was, $theirs);
  $why = _provision_git_undo_rebase($git_path, $was, $aside, $outside ? $outside : array());
  if ($why !== '') {
    return dt('The pull stopped half way in !path, and this task did not bring it back whole.', array('!path' => $git_path)) . ' ' . $why;
  }
  $stands = $force || $aside || $outside !== array()
    ? dt('The code is on the branch !branch again, on the commit it stood on.', array('!branch' => $was['branch']))
    : dt('The code is on the branch !branch again, as it was.', array('!branch' => $was['branch']));
  if ($force) {
    $stands .= ' ' . dt('Changes that were not committed were thrown away by the reset before the pull.');
  }
  if ($aside) {
    $stands .= ' ' . dt('What Git had put aside of them is on its stash list: "git stash pop" on the command line brings it.');
  }
  $stands .= _provision_git_outside_words($git_path, $outside, $theirs);
  _provision_git_pull_keep($git_path, $was, $theirs, $commit, $files);
  if (!$files) {
    return dt('Git stopped while it put the commits of this server on top of the new code, though no file has met. The pull was undone.') . ' ' . $stands . ' ' . dt("Git's own reason is below.");
  }
  $met = array('branch' => $was['branch'], 'commit' => $commit, 'files' => $files);
  return _provision_git_met_words($git_path, $met) . ' ' . dt('The pull was undone.') . ' ' . $stands . "\n" . _provision_git_met_way_on($met);
}

/**
 * What the pushed code brings and this server had outside Git, or FALSE when that
 * was not looked at.
 */
function _provision_git_pull_outside($git_path, $was, $theirs) {
  $added = $was['outside'] === FALSE || !preg_match('/^[0-9a-f]{40,64}\z/', $theirs) ? FALSE
    : _provision_git_names($git_path, 'git diff --name-only --no-renames --diff-filter=A -z ' . $was['commit'] . ' ' . $theirs . ' --');
  if ($added === FALSE) {
    return FALSE;
  }
  $there = array_flip($was['outside']);
  $files = array();
  foreach ($added as $file) {
    // A folder that lies outside as a whole is listed alone, with a stroke behind.
    $name = $file;
    while (!isset($there[$name]) && ($at = strrpos(rtrim($name, '/'), '/')) !== FALSE) {
      $name = substr($name, 0, $at + 1);
    }
    if (isset($there[$name])) {
      $files[] = $file;
    }
  }
  return $files;
}

/**
 * Write those of these files again that are gone, and say what they hold.
 */
function _provision_git_outside_words($git_path, $files, $theirs) {
  if ($files === FALSE) {
    return ' ' . dt('Files outside Git were not looked at: one that the pushed code has as well can be gone.');
  }
  $gone = function ($file) use ($git_path) {
    return !file_exists("$git_path/$file") && !is_link("$git_path/$file");
  };
  foreach (array_chunk(array_filter($files, $gone), 200) as $some) {
    drush_shell_cd_and_exec($git_path, 'git --literal-pathspecs restore -q --source=' . $theirs . ' --worktree -- ' . implode(' ', array_map('provision_git_quote', $some)));
  }
  clearstatcache();
  $lost = array_values(array_filter($files, $gone));
  $kept = array_values(array_diff($files, $lost));
  return ($kept ? ' ' . dt('These files lie outside Git on this server, and the pushed code has them as well. They hold the pushed content now, not what this server had in them: !files.', array('!files' => _provision_git_some($kept))) : '')
    . ($lost ? ' ' . dt('These files lay outside Git on this server, and are gone, as the pushed code has them as well: !files.', array('!files' => _provision_git_some($lost))) : '');
}

/**
 * Go back from an open rebase to the branch and the commit it began on.
 *
 * Not "git rebase --abort": it looks at every file, and fails half way where the
 * lock of the codebase's own Drush has closed a folder. These three touch only
 * what differs, and hold back where something has changed since.
 *
 * @param array $was
 *   The branch and the commit it began on.
 * @param bool $aside
 *   Set when changes Git had put aside did not go back into the files.
 * @param array $keep
 *   Files that stay on the disk, though the branch does not have them.
 *
 * @return string
 *   Why the code does not stand where it stood and what somebody does then, or
 *   an empty string.
 */
function _provision_git_undo_rebase($git_path, $was, &$aside = FALSE, $keep = array()) {
  $stash = _provision_git_rebase_part($git_path, 'autostash');
  $ref = provision_git_quote('refs/heads/' . $was['branch']);
  if (_provision_git_answer($git_path, 'git rev-parse -q --verify ' . $ref, '/^([0-9a-f]{40,64})\z/') !== $was['commit']) {
    return dt('The branch !branch has moved since, and to undo the pull would set it back. On the command line, "git branch a-new-name !branch" keeps what was put on it. After that "git rebase --abort" undoes the pull. Or ask your host.', array('!branch' => $was['branch']));
  }
  // What Git has not in its index it leaves on the disk. The index is put back
  // when the undo holds back: somebody may go on with the rebase.
  $index = $git_path . '/.git/index';
  $copy = $keep ? @tempnam($git_path . '/.git', 'panel-') : FALSE;
  if ($copy && !@copy($index, $copy)) {
    @unlink($copy);
    $copy = FALSE;
  }
  foreach ($copy ? array_chunk($keep, 200) : array() as $some) {
    drush_shell_cd_and_exec($git_path, 'git update-index --force-remove -- ' . implode(' ', array_map('provision_git_quote', $some)));
  }
  $done = drush_shell_cd_and_exec($git_path, 'git -c core.fileMode=false reset --merge ' . $was['commit']);
  $said = implode("\n", drush_shell_exec_output());
  if ($copy) {
    $done ? @unlink($copy) : @rename($copy, $index);
  }
  if (!$done) {
    return dt('Git held back, most likely as a file was changed here since the pull began; its own reason is below. On the command line, "git rebase --abort" undoes the pull, and it throws away what has changed here since then: keep a copy of that first. Or ask your host.') . "\n" . $said;
  }
  if (!drush_shell_cd_and_exec($git_path, 'git rebase --quit') || !drush_shell_cd_and_exec($git_path, "git symbolic-ref -m '" . PROVISION_GIT_PULL_ACTION . " (undone)' HEAD " . $ref)) {
    return _provision_git_undo_rest($git_path, $was) . "\n" . implode("\n", drush_shell_exec_output());
  }
  // Changes Git had put aside by a setting of the owner's. It keeps them on its
  // list when they do not fit any more.
  if ($stash !== '' && !drush_shell_cd_and_exec($git_path, 'git stash pop --index') && !drush_shell_cd_and_exec($git_path, 'git stash pop')) {
    $aside = TRUE;
    drush_log(dt("Changes that were not committed are on Git's stash list, as they could not be put back: \"git stash pop\" brings them.\n!errors", array('!errors' => implode("\n", drush_shell_exec_output()))), 'warning');
  }
  $now = _provision_git_stand($git_path);
  return $now['branch'] === $was['branch'] && $now['commit'] === $was['commit'] && !provision_git_open_work($git_path . '/.git') ? '' : _provision_git_undo_rest($git_path, $was);
}

/**
 * What is left to do when the files are back and the rest is not.
 */
function _provision_git_undo_rest($git_path, $was) {
  $open = provision_git_open_work($git_path . '/.git');
  return dt('The files are those of the branch !branch again.', array('!branch' => $was['branch'])) . ' '
    . ($open && $open[0] === 'rebase' ? dt('On the command line, "git rebase --quit" ends the rebase, and "git checkout !branch" puts the code on its branch.', array('!branch' => $was['branch'])) : dt('No rebase is open any more. On the command line, "git checkout !branch" puts the code on its branch.', array('!branch' => $was['branch'])));
}

/**
 * Keep for the next pull which two commits this one was about, and what met.
 *
 * By a new file and a new name, so that a link of that name is not followed. The
 * names are encoded, as one that is no UTF-8 leaves nothing of the JSON.
 */
function _provision_git_pull_keep($git_path, $was, $theirs, $commit = '', $files = array()) {
  $text = json_encode(array('branch' => $was['branch'], 'mine' => $was['commit'], 'theirs' => $theirs, 'commit' => $commit, 'files' => array_map('rawurlencode', $files), 'time' => time()));
  $new = $text && $theirs !== '' ? @tempnam($git_path . '/.git', 'panel-') : FALSE;
  if ($new && (@file_put_contents($new, $text) !== strlen($text) || !@rename($new, $git_path . '/.git/' . PROVISION_GIT_PULL_MET))) {
    @unlink($new);
  }
}

/**
 * What the last pull that failed has kept, or an empty array.
 *
 * Its values go into commands and into the log, and a file can be changed by
 * others. A note that is not as _provision_git_pull_keep() writes it is removed.
 */
function _provision_git_pull_met_read($note) {
  $met = is_file($note) ? json_decode((string) file_get_contents($note), TRUE) : NULL;
  $good = isset($met['branch'], $met['files'], $met['time']) && provision_git_ref_is_valid($met['branch'])
    && is_int($met['time']) && $met['time'] > 0 && $met['time'] <= time()
    && is_array($met['files']) && count(array_filter($met['files'], 'is_string')) === count($met['files']);
  if ($good) {
    $met['files'] = array_map('rawurldecode', array_values($met['files']));
    $good = count(array_filter($met['files'], 'provision_git_file_is_valid')) === count($met['files']);
  }
  // Without a file that met there is no commit to name.
  foreach ($good && !$met['files'] ? array('mine', 'theirs') : array('mine', 'theirs', 'commit') as $name) {
    $good = $good && isset($met[$name]) && is_string($met[$name]) && preg_match('/^[0-9a-f]{40,64}\z/', $met[$name]);
  }
  if (!$good) {
    @unlink($note);
    return array();
  }
  return $met;
}

/**
 * Why a pull does not try the same two commits again, or an empty string.
 *
 * A pull that stops writes the new code into the files and takes it out again,
 * and one that fails has given back what BOA had changed. A site that is pulled
 * every minute would show that to its visitors, and get a Verify, each time.
 * Where files have met no pull can work. What else has failed can be mended with
 * nothing to see here, so only an automatic pull rests, and for an hour.
 */
function _provision_git_pull_met_before($git_path) {
  $note = $git_path . '/.git/' . PROVISION_GIT_PULL_MET;
  $met = _provision_git_pull_met_read($note);
  if (!$met) {
    return '';
  }
  $now = _provision_git_stand($git_path);
  if ($now['branch'] !== $met['branch'] || $now['commit'] !== $met['mine']) {
    @unlink($note);
    return '';
  }
  $again = $met['time'] + PROVISION_GIT_PULL_REST;
  if (!$met['files'] && (!drush_get_option('automatic') || time() >= $again)) {
    return '';
  }
  $follows = _provision_git_follows($git_path, $now['branch']);
  if (!$follows || _provision_git_remote_commit($git_path, $follows[0], $follows[1]) !== $met['theirs']) {
    // Something new, or no answer: the pull finds out by itself.
    return '';
  }
  if (!$met['files']) {
    return dt('This automatic pull did not begin, and nothing was changed: the pull of !then has failed, and nothing new has come since. The next one tries again after !again; a Git pull you run yourself tries at once.', array('!then' => date('Y-m-d H:i T', $met['time']), '!again' => date('Y-m-d H:i T', $again)));
  }
  return _provision_git_met_words($git_path, $met) . ' ' . dt('Nothing new has come since the last pull stopped there, so this one did not begin. Nothing was changed.') . "\n" . _provision_git_met_way_on($met);
}

/**
 * Which files met, and which commit of this server.
 */
function _provision_git_met_words($git_path, $met) {
  $date = _provision_git_answer($git_path, 'git log -1 --date=iso --format=%cd ' . provision_git_quote($met['commit']), '/^(\d\d\d\d-\d\d-\d\d \d\d:\d\d)/');
  return dt('These files were changed in a commit of this server and in the code that was pushed, in the same place: !files. The commit is !commit of !date, !message.', array(
    '!files' => _provision_git_some($met['files']),
    '!commit' => substr($met['commit'], 0, 10),
    '!date' => $date,
    '!message' => _provision_git_typed($git_path, $met['commit']),
  ));
}

/**
 * What somebody typed for a commit. Each commit of the panel has the same first
 * line, and the typed ones between two lines of signs.
 */
function _provision_git_typed($git_path, $commit) {
  $lines = drush_shell_cd_and_exec($git_path, 'git log -1 --format=%B ' . provision_git_quote($commit)) ? array_values(array_filter(array_map('trim', drush_shell_exec_output()), 'strlen')) : array();
  if ($lines && $lines[0] === 'Provision Git Commit') {
    $signs = array_keys(preg_grep('/^={5,}\z/', $lines));
    $lines = $signs ? array_slice($lines, $signs[0] + 1, isset($signs[1]) ? $signs[1] - $signs[0] - 1 : NULL) : array();
    // Without a message the signs stand before the name alone.
    $lines = $lines && strpos($lines[0], 'Committed by user ') === 0 ? array() : $lines;
  }
  return $lines ? '"' . $lines[0] . '"' : dt('without a message');
}

/**
 * How somebody brings the two together.
 */
function _provision_git_met_way_on($met) {
  if (!_provision_git_can_push(d()->repo_url)) {
    return dt('Bring the two together on the command line.') . ' ' . _provision_git_no_push_words();
  }
  return dt('To bring the two together: run Git checkout with a new name, "Create a new branch." and "Push the new branch." checked. Merge that branch into !branch in the repository, with a merge commit: do not squash or rebase it, or the same files meet again. Then run Git checkout with the name !branch and "Create a new branch." unchecked: this checks "Run git reset --hard before checkout?" as well, and throws away what is not committed by then. Then run Git pull.', array('!branch' => $met['branch']));
}

/**
 * That a pull has left part of the new code behind, or an empty string.
 *
 * Git writes the files one by one and stops at the first it cannot write, with
 * no rebase open.
 */
function _provision_git_pull_written($git_path, $was, $said) {
  if (!preg_match("/unable to (?:unlink old|create file) '?([^':\n]+)'?:/", $said, $match)) {
    return '';
  }
  $now = _provision_git_stand($git_path);
  $written = array_diff($now['differ'], $was['differ']);
  // A new file is not Git's yet. It was not there before, or Git had refused.
  if (drush_shell_cd_and_exec($git_path, "git -c core.quotePath=false diff --name-only --diff-filter=A HEAD '@{upstream}' --")) {
    foreach (drush_shell_exec_output() as $file) {
      if (is_file($git_path . '/' . $file)) {
        $written[] = $file;
      }
    }
  }
  if ($written) {
    drush_set_option('git_pull_touched', 1);
  }
  return $written ? dt('Git could not write in the folder !folder. Part of the pushed code is on the disk, and the rest is not: !files.', array('!folder' => dirname($match[1]), '!files' => _provision_git_some(array_values(array_unique($written))))) : '';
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
