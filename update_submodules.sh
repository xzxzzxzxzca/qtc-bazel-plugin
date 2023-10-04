#!/usr/bin/env bash

set -x
set -e
set -u
set -o pipefail

SCRIPT="$0"
SCRIPT_DIR=$(dirname "$SCRIPT")

cd "$SCRIPT_DIR"

# Setup sparce checkout of a git submodule and update it.
# @arg $1 - git submodule logical name (corresponding section name in in .gitmodules)
# @arg $2 - path to git submodule
# @note: there must be a file at "${sm_path}_sparse-checkout.txt" containing the checkout
# expressions.
function setup_sparse_submodule() {
  sm_name="$1"
  sm_path="$2"

  git submodule init -- "${sm_path}"
  git -C "$sm_path" config core.sparseCheckout true
  mod_info_dir=".git/modules/${sm_name}/info"
  mkdir -p "${mod_info_dir}"
  cp "${sm_path}_sparse-checkout.txt" "${mod_info_dir}/sparse-checkout"
  git submodule update --force --checkout --depth 1 -- "${sm_path}"
}

setup_sparse_submodule "bazel" "src/3rd_party/bazel"
