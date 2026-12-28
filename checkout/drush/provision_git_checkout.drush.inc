<?php

/**
 * Implementation of hook_drush_command().
 */
function provision_git_checkout_drush_command() {
  $items['provision-git-checkout'] = array(
    'description' => 'Git checkout a branch or tag in a specified location.',
    'bootstrap' => DRUSH_BOOTSTRAP_DRUSH,
    'arguments' => array(
      'git_ref' => dt('Parameter for the git checkout command'),
    ),
    'options' => array(
      'branch' => "Optional: If the branch doesn't exist, create it. Equivalent to git checkout -b branchname",
      'push' => "Optional: Push the new branch to the remote origin.",
      'reset' => "Optional: Reset changes before checking out. Uncommitted changes will be lost."
    )
  );
  return $items;
}

/**
 * Pre provision-git-checkout hook
 */
function drush_provision_pre_provision_git_checkout() {
  provision_git_is_repo();
}

/**
 * Implements the provision-git_checkout command
 */
function drush_provision_git_checkout($git_ref) {

  // Get URL and path from d()
  // @TODO: Move to a validate hook.
  if (!$git_ref) {
    $git_ref = d()->git_ref;
  }
  if (d()->type == 'site') {
    $path = d()->site_path;
  }
  else {
    $path = d()->root;
  }

  // Make sure there is a git ref
  if (empty($git_ref)) {
    return drush_set_error('DRUSH_PROVISION_GIT_CHECKOUT_FAILED', dt("Git checkout failed: No git_ref specified."));
  }

  $git_ref = is_string($git_ref) ? trim($git_ref) : '';
  if (!provision_git_ref_is_valid($git_ref)) {
    return drush_set_error('DRUSH_PROVISION_GIT_CHECKOUT_FAILED', dt("Git checkout failed: !git_ref is not a name Git accepts for a branch, a tag or a commit.", array('!git_ref' => json_encode($git_ref))));
  }

  // Before anything is reset, so that nothing is thrown away for a checkout that
  // does not happen. What is on this server already needs no answer.
  $said = provision_process('git fetch', $path, 'Asking the repository...', array(), TRUE, NULL, FALSE);
  $heard = drush_get_context('provision_process_result')->isSuccessful();
  if (!$heard) {
    drush_log(dt("The repository did not answer, so this task goes by what the server has of it.\n!errors", array('!errors' => $said)), 'warning');
  }
  $why = _provision_git_checkout_refusal($path, drush_get_option('repo_path', $path) . '/.git', $git_ref, $heard);
  if ($why !== '') {
    drush_set_error('DRUSH_PROVISION_GIT_CHECKOUT_FAILED', $why);
    _provision_git_update_git_meta_data();
    return;
  }

  // Only git reset --hard if option says so.
  if (drush_get_option('reset') == TRUE) {
    provision_process("git reset --hard", $path);
  }

  drush_log(dt('Checking out git reference !git_ref', array('!git_ref' => $git_ref), 'ok'));

  $git_ref_arg = provision_git_quote($git_ref);
  if (drush_get_option('branch')) {
    $command = "git checkout -b $git_ref_arg";
  }
  elseif (!drush_shell_cd_and_exec($path, 'git show-ref -q --verify ' . provision_git_quote("refs/heads/$git_ref"))
    && drush_shell_cd_and_exec($path, 'git show-ref -q --verify ' . provision_git_quote("refs/remotes/origin/$git_ref"))) {
    // A branch of the repository that is not on this server yet. By its short
    // name Git would go to a tag that is called the same.
    $command = "git checkout -b $git_ref_arg --track " . provision_git_quote("refs/remotes/origin/$git_ref");
  }
  else {
    $command = "git checkout $git_ref_arg --";
  }

  provision_process($command, $path);
  _provision_git_update_git_meta_data($git_ref);

  // Only a new branch is pushed. The form hides "Push the new branch" when
  // none is made, but its value stays on.
  if (drush_get_option('branch') && drush_get_option('push') && !drush_get_error()) {
    _provision_git_push_branch($path, _provision_git_can_push(d()->repo_url));
  }
}

/**
 * Why a checkout cannot be done or what it would lose, or an empty string.
 *
 * @param string $git
 *   The .git folder of the repository.
 * @param bool $heard
 *   Whether the repository elsewhere has just answered.
 */
function _provision_git_checkout_refusal($path, $git, $git_ref, $heard) {
  $kept = dt('Nothing was changed.');
  $open = provision_git_open_work($git);
  if (drush_get_option('branch')) {
    if ($open) {
      return _provision_git_open_words($open, $kept);
    }
    if (drush_shell_cd_and_exec($path, 'git show-ref -q --verify ' . provision_git_quote("refs/heads/$git_ref"))) {
      return dt('There is a branch !name on this server already.', array('!name' => $git_ref)) . ' ' . $kept . ' ' . dt('Give another name, or go to that branch with "Create a new branch." unchecked.');
    }
    return '';
  }

  $to = _provision_git_answer($path, 'git rev-parse -q --verify ' . provision_git_quote($git_ref . '^{commit}'), '/^([0-9a-f]{40,64})\z/');
  if ($to === '' && _provision_git_answer($path, "git for-each-ref --format='%(refname)' " . provision_git_quote("refs/remotes/*/$git_ref"), '/^(\S+)\z/') === '') {
    return ($heard ? dt('There is no branch, no tag and no commit !name, neither on this server nor in the repository.', array('!name' => $git_ref))
      : dt('There is no branch, no tag and no commit !name on this server, and the repository did not answer.', array('!name' => $git_ref))) . ' ' . $kept;
  }

  $lost = _provision_git_lost_commits($path, $git, $to);
  if ($lost && $open) {
    return dt('A !kind is open in this repository, and commits stand there that are on no branch, on no tag and not in the repository: !count. This checkout would lose them.', array('!kind' => $open[0], '!count' => $lost)) . ' ' . $kept . ' '
      . dt('The command "git branch a-new-name" keeps them on a branch and moves nothing. Then run this task again.');
  }
  if ($lost) {
    return dt('The code stands on no branch, and commits made there are on no branch, on no tag and not in the repository: !count. This checkout would lose them.', array('!count' => $lost)) . ' ' . $kept . ' '
      . dt('Run Git checkout with a new name first, and with "Create a new branch." checked: it takes them along.');
  }
  return '';
}

/**
 * How many commits a checkout away from no branch leaves on nothing.
 *
 * @param string $to
 *   The commit that is checked out, when this server has it.
 */
function _provision_git_lost_commits($path, $git, $to) {
  if (_provision_git_answer($path, 'git symbolic-ref -q HEAD', '#^(refs/heads/\S+)\z#') !== '') {
    return 0;
  }
  $kept = ' --not ' . $to . ' --branches --tags --remotes';
  $number = '/^[0-9a-f]{40,64}\z/';
  $lost = drush_shell_cd_and_exec($path, 'git rev-list HEAD' . $kept) ? preg_grep($number, drush_shell_exec_output()) : array();
  // A rebase makes copies of commits. While their originals are kept, by the
  // branch it moves, the copies are no loss.
  foreach ($lost ? array('rebase-merge', 'rebase-apply') : array() as $rebase) {
    $from = trim((string) @file_get_contents("$git/$rebase/orig-head"));
    if (preg_match($number, $from) && _provision_git_answer($path, "git rev-list --count $from" . $kept, '/^(\d+)\z/') === '0'
      && drush_shell_cd_and_exec($path, "git rev-list --cherry-pick --right-only $from...HEAD")) {
      $lost = array_intersect($lost, drush_shell_exec_output());
    }
  }
  return count($lost);
}

/**
 * Implements hook_post_hosting_TASK_TYPE_task().
 *
 * After checkout, run a full hostmaster verify task to ensure git metadata is saved.
 */
function hosting_git_post_hosting_git_checkout_task($task, $data) {
  _hosting_git_record_ref($task, $data);
  _hosting_git_verify_site_platform($task);
}
