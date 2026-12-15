#!/usr/bin/env bash
# Applies the GitHub repository settings described in SECURITY.md / the PR that added it.
# NOT run automatically. Run it yourself, as the repository admin, AFTER the first pull request is merged
# (the required status checks "build" and "test" only exist once CI has run once).
#
# Usage:  scripts/harden-repo.sh --dry-run     show every API call, change nothing (no login needed)
#         scripts/harden-repo.sh               apply (needs: gh auth login, with admin rights on the repo)
#         REPO=owner/name scripts/harden-repo.sh   to target another repository
#
# It is idempotent: rulesets are found by name and updated, the other settings are plain PUT/PATCH calls.
set -euo pipefail

REPO="${REPO:-j0rd4nc0d3s/neopatch_toca_touring_car}"
DRY=0
case "${1:-}" in
  --dry-run) DRY=1 ;;
  "") ;;
  -h|--help) sed -n '2,12p' "$0"; exit 0 ;;
  *) echo "unknown argument: $1 (use --dry-run or no argument)" >&2; exit 2 ;;
esac

command -v jq >/dev/null || { echo "jq is required" >&2; exit 1; }
if (( ! DRY )); then
  command -v gh >/dev/null || { echo "gh (GitHub CLI) is required" >&2; exit 1; }
  gh auth status >/dev/null 2>&1 || { echo "run 'gh auth login' first" >&2; exit 1; }
fi

# Repository role id of "Admin" for ruleset bypass actors (5 = Admin, 2 = Maintain, 4 = Write).
ADMIN_ROLE_ID=5

call() { # call METHOD PATH [JSON-BODY]
  local method="$1" path="$2" body="${3:-}"
  if (( DRY )); then
    echo "[dry-run] gh api -X $method $path"
    [[ -n "$body" ]] && printf '%s\n' "$body" | jq -c . | sed 's/^/            /'
    return 0
  fi
  if [[ -n "$body" ]]; then
    printf '%s' "$body" | gh api -X "$method" "$path" -H "Accept: application/vnd.github+json" --input - >/dev/null
  else
    gh api -X "$method" "$path" -H "Accept: application/vnd.github+json" >/dev/null
  fi
  echo "ok: $method $path"
}

upsert_ruleset() { # upsert_ruleset NAME JSON
  local name="$1" body="$2" id=""
  printf '%s' "$body" | jq -e . >/dev/null   # the JSON must be valid
  if (( ! DRY )); then
    id="$(gh api "repos/$REPO/rulesets" --jq ".[] | select(.name == \"$name\") | .id" | head -n 1)"
  fi
  if [[ -n "$id" ]]; then
    echo "ruleset '$name' exists (id $id): updating"
    call PUT "repos/$REPO/rulesets/$id" "$body"
  else
    echo "ruleset '$name': creating"
    call POST "repos/$REPO/rulesets" "$body"
  fi
}

echo "Repository: $REPO  (dry-run: $DRY)"

# 1) main: pull request required, code-owner review, CI checks, up-to-date branch, resolved conversations,
#    linear history, no force-push, no deletion. Repository admins may bypass ONLY through a pull request
#    (so the owner can merge their own PR once checks pass, but cannot push straight to main).
upsert_ruleset "protect-main" "$(jq -n --argjson role "$ADMIN_ROLE_ID" '{
  name: "protect-main", target: "branch", enforcement: "active",
  conditions: { ref_name: { include: ["~DEFAULT_BRANCH"], exclude: [] } },
  bypass_actors: [ { actor_id: $role, actor_type: "RepositoryRole", bypass_mode: "pull_request" } ],
  rules: [
    { type: "deletion" },
    { type: "non_fast_forward" },
    { type: "required_linear_history" },
    { type: "pull_request", parameters: {
        required_approving_review_count: 1,
        dismiss_stale_reviews_on_push: true,
        require_code_owner_review: true,
        require_last_push_approval: true,
        require_extra_approval_for_unattributed_changes: true,
        required_review_thread_resolution: true,
        allowed_merge_methods: ["squash", "rebase"] } },
    { type: "required_status_checks", parameters: {
        strict_required_status_checks_policy: true,
        do_not_enforce_on_create: false,
        required_status_checks: [ { context: "build" }, { context: "test" } ] } }
  ] }')"

# 2) Release tags v*: only admins can create them (bypass "always" on this ruleset only)...
upsert_ruleset "release-tags-create-admin-only" "$(jq -n --argjson role "$ADMIN_ROLE_ID" '{
  name: "release-tags-create-admin-only", target: "tag", enforcement: "active",
  conditions: { ref_name: { include: ["refs/tags/v*"], exclude: [] } },
  bypass_actors: [ { actor_id: $role, actor_type: "RepositoryRole", bypass_mode: "always" } ],
  rules: [ { type: "creation" } ] }')"

#    ...and nobody (no bypass actors) can move or delete them.
upsert_ruleset "release-tags-immutable" "$(jq -n '{
  name: "release-tags-immutable", target: "tag", enforcement: "active",
  conditions: { ref_name: { include: ["refs/tags/v*"], exclude: [] } },
  bypass_actors: [],
  rules: [ { type: "update" }, { type: "deletion" } ] }')"

# 3) Security features.
call PATCH "repos/$REPO" '{"security_and_analysis":{"secret_scanning":{"status":"enabled"},"secret_scanning_push_protection":{"status":"enabled"}}}'
call PUT "repos/$REPO/private-vulnerability-reporting"
call PUT "repos/$REPO/vulnerability-alerts"          # Dependabot alerts
call PUT "repos/$REPO/automated-security-fixes"      # Dependabot security updates

# 4) Actions: GITHUB_TOKEN read-only by default, and workflows cannot approve pull requests.
call PUT "repos/$REPO/actions/permissions/workflow" '{"default_workflow_permissions":"read","can_approve_pull_request_reviews":false}'
#    Only GitHub-owned actions may run (all of ours are: actions/*, github/codeql-action), and every
#    action must be pinned to a full commit SHA (they are).
call PUT "repos/$REPO/actions/permissions" '{"enabled":true,"allowed_actions":"selected","sha_pinning_required":true}'
call PUT "repos/$REPO/actions/permissions/selected-actions" '{"github_owned_allowed":true,"verified_allowed":false,"patterns_allowed":[]}'

# 5) Merge settings (same as neopatch_colin_mcrae_rally): no merge commits (linear history), squash or rebase,
#    delete the branch after merging.
call PATCH "repos/$REPO" '{"allow_merge_commit":false,"allow_squash_merge":true,"allow_rebase_merge":true,"allow_auto_merge":false,"delete_branch_on_merge":true}'

echo "Done."
