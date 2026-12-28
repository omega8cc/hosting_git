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

  // Commits that hang on no branch go with the checkout, and nobody finds them
  // again. A new branch takes them along.
  $top = drush_get_option('repo_path', $path);
  if (!drush_get_option('branch') && _provision_git_open_work($top) === ''
    && _provision_git_answer($path, 'git symbolic-ref -q HEAD', '#^(refs/heads/\S+)\z#') === '') {
    $lost = (int) _provision_git_answer($path, 'git rev-list --count HEAD --not --branches --tags --remotes', '/^(\d+)\z/');
    if ($lost > 0) {
      drush_set_error('DRUSH_PROVISION_GIT_CHECKOUT_FAILED', dt('The code stands on no branch, and commits made there are on no branch, on no tag and not in the repository: !count. This checkout would lose them. Nothing was changed. Run Git checkout with a new name first, and check "Create a new branch.".', array('!count' => $lost)));
      _provision_git_update_git_meta_data();
      return;
    }
  }

  // Only git reset --hard if option says so.
  if (drush_get_option('reset') == TRUE) {
    provision_process("git reset --hard", $path);
  }
  provision_process("git fetch", $path);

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
    if (_provision_git_can_push(d()->repo_url)) {
      _provision_git_push_branch($path);
    }
    else {
      drush_log(_provision_git_no_push_words(), 'warning');
    }
  }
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
