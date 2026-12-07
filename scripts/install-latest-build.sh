#!/usr/bin/env bash
# install-latest-build.sh — download latest CI artifact and install on Xbox
#
# Usage:
#   source ~/.config/xllama/xbox-env
#   ./scripts/install-latest-build.sh [branch] [--bench] [--provision] [--store]
#
# Defaults to the current git branch if no branch argument is given.
# Requires: gh CLI (authenticated), jq, curl.
#
# By default the app launches into the normal UI. Pass --bench to also upload
# bench.flag so the next launch runs headless bench mode (delete
# LocalState\bench.flag via WDP before UI or validate-console.sh otherwise).
# Updates preserve LocalState; --provision is optional for fresh installations.
# --provision does it for the console-gate model set, after the registration has
# settled (provisioning too early lands in a container the OS then resets).
#
# Store SKU is not distributed by this fork.
# No local Windows VM: packages come from GitHub Actions windows-2022 only.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

UPLOAD_BENCH=false
PROVISION=false
STORE_SKU=false
BRANCH=""
for arg in "$@"; do
	case "$arg" in
	--bench) UPLOAD_BENCH=true ;;
	--provision) PROVISION=true ;;
	--store) STORE_SKU=true ;;
	*) [[ -z "$BRANCH" ]] && BRANCH="$arg" ;;
	esac
done
# The model set the console gates need (validate-console.sh). Kept here because an
# MSIX uninstall wipes LocalState, so every install invalidates it — three gate
# runs were spent rediscovering that before this flag existed.
# sd-turbo-fp16 belongs here and was missing until 2026-07-30: the list claimed
# to be what the gates need, `all` ran nine gates, and taesd failed on
# "sd-turbo-fp16 incomplete" — a fourth run spent on exactly what this list
# exists to prevent. If a gate seeds a model, it is named here.
GATE_MODELS=(smollm2-360m-cpu-int4 smollm2-360m-dml-fp16-v2 lfm25-350m
	qwen25-coder-0.5b lfm25-1.2b-thinking sd-turbo-fp16)
BRANCH="${BRANCH:-$(git -C "$REPO_ROOT" rev-parse --abbrev-ref HEAD)}"
ARTIFACT_NAME="xAI-Studio-Xbox"
if [[ "$STORE_SKU" == true ]]; then
	echo "ERROR: Store SKU is not distributed by xAI Studio." >&2
	exit 1
fi
WORK_DIR="/tmp/xllama-install-$$"

: "${XBOX_IP:?XBOX_IP not set — run: source ~/.config/xllama/xbox-env}"
: "${XBOX_USER:?XBOX_USER not set}"
: "${XBOX_PASS:?XBOX_PASS not set}"

cleanup() { rm -rf "$WORK_DIR"; }
trap cleanup EXIT
# shellcheck disable=SC1091
source "${SCRIPT_DIR}/wdp-curl-auth.sh"
wdp_setup_curl_auth

echo "==> Looking for latest successful build-uwp run on branch: ${BRANCH} (artifact: ${ARTIFACT_NAME})"

RUN_ID=""
if [[ "$STORE_SKU" == true ]]; then
	# Store SKU is only produced by workflow_dispatch -f store_sku=true; walk
	# recent successful runs and pick the first that lists the artifact (API,
	# no download probe).
	while IFS= read -r candidate; do
		[[ -z "$candidate" || "$candidate" == "null" ]] && continue
		if gh api "repos/ChristopheCONIGLIO/xAIstudio/actions/runs/${candidate}/artifacts" \
			--jq '.artifacts[].name' 2>/dev/null | grep -qx "$ARTIFACT_NAME"; then
			RUN_ID="$candidate"
			break
		fi
	done < <(gh run list \
		--repo ChristopheCONIGLIO/xAIstudio \
		--branch "$BRANCH" \
		--workflow build-uwp \
		--status success \
		--limit 20 \
		--json databaseId \
		--jq '.[].databaseId' 2>/dev/null || true)
else
	RUN_ID=$(gh run list \
		--repo ChristopheCONIGLIO/xAIstudio \
		--branch "$BRANCH" \
		--workflow build-uwp \
		--status success \
		--limit 1 \
		--json databaseId \
		--jq '.[0].databaseId' 2>/dev/null || echo "")
fi

if [[ -z "$RUN_ID" || "$RUN_ID" == "null" ]]; then
	echo "No successful build-uwp run with artifact '${ARTIFACT_NAME}' on branch '${BRANCH}'." >&2
	if [[ "$STORE_SKU" == true ]]; then
		echo "Trigger a Store SKU build (no Windows VM):" >&2
		echo "  gh workflow run build-uwp.yml -f store_sku=true --ref ${BRANCH}" >&2
	fi
	echo "Check: gh run list --branch $BRANCH --workflow build-uwp" >&2
	exit 1
fi

echo "==> Run ID: ${RUN_ID}"

mkdir -p "$WORK_DIR"
echo "==> Downloading artifact '${ARTIFACT_NAME}' ..."
gh run download "$RUN_ID" \
	--repo ChristopheCONIGLIO/xAIstudio \
	--name "$ARTIFACT_NAME" \
	--dir "$WORK_DIR"

MSIX=$(find "$WORK_DIR" -name "*.msix" | sort | head -1)
if [[ -z "$MSIX" ]]; then
	echo "No .msix found in downloaded artifact." >&2
	ls -la "$WORK_DIR" >&2
	exit 1
fi

echo "==> Found MSIX: $MSIX"

# Update in place to preserve LocalState and installed models.
echo "==> Installing on Xbox at ${XBOX_IP} ..."
"${SCRIPT_DIR}/deploy.sh" "$MSIX"

NEW_PFN=$("${SCRIPT_DIR}/deploy.sh" pfn 2>/dev/null || echo "")

# Upload bench.flag only when --bench is passed, so a normal install launches
# straight into the UI (no leftover headless-bench state to clean up).
# LocalState may not be accessible via WDP right after a fresh install (before first app run).
# Strategy: try once; if it fails, start the app briefly to init LocalState, stop it, retry.
if [[ "$UPLOAD_BENCH" == true && -n "$NEW_PFN" ]]; then
	echo ""
	echo "==> Uploading bench.flag (--bench) ..."
	touch /tmp/bench.flag
	if ! "${SCRIPT_DIR}/deploy.sh" upload-file /tmp/bench.flag "$NEW_PFN" "" 2>/dev/null; then
		echo "  (first upload failed — starting app briefly to init LocalState...)"
		"${SCRIPT_DIR}/deploy.sh" start-app "$NEW_PFN" || true
		sleep 5
		"${SCRIPT_DIR}/deploy.sh" stop-app "$NEW_PFN" || true
		sleep 2
		echo "  Retrying bench.flag upload ..."
		"${SCRIPT_DIR}/deploy.sh" upload-file /tmp/bench.flag "$NEW_PFN" "" ||
			echo "  WARNING: bench.flag upload failed; upload manually with: deploy.sh upload-file /tmp/bench.flag $NEW_PFN ''"
	fi
fi

echo ""
echo "==> Starting app ..."
sleep 2
"${SCRIPT_DIR}/deploy.sh" start-app || true

if [[ "$PROVISION" == true ]]; then
	# Wait for the registration to settle first: files written into a container the
	# OS is still swapping are silently lost (provision-models.sh verifies, so this
	# shows up as a FAIL rather than a mystery, but the wait avoids the round trip).
	echo ""
	echo "==> Waiting 60s for the MSIX registration to settle before provisioning ..."
	sleep 60
	echo "==> Provisioning the console-gate model set ..."
	"${SCRIPT_DIR}/provision-models.sh" --force "${GATE_MODELS[@]}"
else
	echo ""
	echo "==> Existing LocalState was not explicitly removed. For a fresh install, console gates may need:"
	echo "      ./scripts/provision-models.sh --force ${GATE_MODELS[*]}"
	echo "    (or re-run this script with --provision)"
fi

echo ""
echo "==> Tailing log (Ctrl-C to stop) ..."
"${SCRIPT_DIR}/deploy.sh" get-log
