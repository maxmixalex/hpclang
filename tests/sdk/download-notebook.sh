#!/usr/bin/env bash
set -euo pipefail

# The name index can lag behind upload finalization. Fetch the immutable ID
# returned by this job and allow time for the archive to become readable.
archive="$RUNNER_TEMP/notebook-download.zip"
curl --fail --silent --show-error --location --retry 4 --retry-all-errors \
    --header "Authorization: Bearer $GH_TOKEN" \
    "$GITHUB_API_URL/repos/$GITHUB_REPOSITORY/actions/artifacts/$ARTIFACT_ID/zip" \
    --output "$archive"
unzip -q "$archive" -d "$RUNNER_TEMP/notebook-download"

cd "$RUNNER_TEMP/notebook-download"
test "$(find . -mindepth 1 | wc -l)" -eq "$1"
sha256sum --strict --check "$RUNNER_TEMP/notebook.sha256"

guide="$GITHUB_SERVER_URL/$GITHUB_REPOSITORY/blob/$GITHUB_SHA/examples/notebook/README.md"
printf '[Download Notebook for %s](%s) · [Installation instructions](%s)\n' \
    "$MODEL" "$ARTIFACT_URL" "$guide" >> "$GITHUB_STEP_SUMMARY"
