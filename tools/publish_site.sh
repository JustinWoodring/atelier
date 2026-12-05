#!/usr/bin/env bash
# Publish the checked Atelier artifact to its existing HTTPS origin.
set -euo pipefail

site_dir=${1:?usage: publish_site.sh SITE_DIRECTORY}
: "${DEPLOY_SSH_KEY:?set DEPLOY_SSH_KEY to the authorized deploy key}"
test -s "$site_dir/index.html"
credentials=$(mktemp -d)
trap 'rm -rf -- "$credentials"' EXIT
umask 077
printf '%s\n' "$DEPLOY_SSH_KEY" > "$credentials/key"
unset DEPLOY_SSH_KEY
# Pin the host's known Ed25519 key, rather than trusting an unauthenticated scan.
cat > "$credentials/known_hosts" <<'EOF'
justinwoodring.com ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAIEKWAWJXwdt2NRFDbqW5llPAYMccs/4ybZFiNUhj/vzm
EOF

activate_release() {
    set -eu
    parent="$HOME/public/justinwoodring_site"
    # Earlier deployments could leave the served tree one directory deeper.
    if [[ -s "$parent/index.html" && ! -e "$parent/public/index.html" ]]; then
        live="$parent"
    elif [[ ! -e "$parent/index.html" && -s "$parent/public/index.html" ]]; then
        live="$parent/public"
    else
        echo "Cannot identify one existing site root under $parent; leaving it untouched." >&2
        exit 1
    fi
    if [[ -L "$parent" || -L "$live" ]]; then
        echo "The site root is a symlink; leaving it untouched." >&2
        exit 1
    fi

    stage=$(mktemp -d "$HOME/public/.atelier-release.XXXXXX")
    next="$stage/site"
    previous="$stage/previous"
    cleanup() {
        status=$?
        if [[ "$status" -ne 0 && -d "$previous" ]]; then
            if [[ -e "$live" || -L "$live" ]] || ! mv -- "$previous" "$live"; then
                echo "Retained the previous release at $previous; restore it to $live." >&2
                return 1
            fi
        fi
        rm -rf -- "$stage"
    }
    trap cleanup EXIT
    trap 'exit 1' HUP INT TERM
    mkdir "$next"
    tar -xf - -C "$next"
    test -s "$next/index.html"
    test -s "$next/index.wasm"
    test -s "$next/.well-known/security.txt"
    test -s "$next/qubit-simulator/index.html"
    chmod --reference="$live" "$next"
    mv -- "$live" "$previous"
    mv -- "$next" "$live"
}

remote_script="$(declare -f activate_release); activate_release"
quoted_script=${remote_script//\'/\'\"\'\"\'}
tar -C "$site_dir" -cf - . | ssh -o BatchMode=yes -o IdentitiesOnly=yes \
    -o ConnectTimeout=15 -o StrictHostKeyChecking=yes -o HostKeyAlgorithms=ssh-ed25519 \
    -o UserKnownHostsFile="$credentials/known_hosts" -i "$credentials/key" \
    justinwoodring@justinwoodring.com "bash -c '$quoted_script'"

# Compare the served release to the artifact, not just the site's status code.
origin=https://justinwoodring.com
release=${GITHUB_SHA:-$(git rev-parse HEAD)}
for page in index.html portfolio/index.html blog/dessendre/index.html atelier/index.html qubit-simulator/index.html; do
    route=${page%index.html}
    curl -fsSL --compressed --retry 2 --max-time 12 "$origin/$route?release=$release" -o "$credentials/live.html"
    cmp "$site_dir/$page" "$credentials/live.html"
done
content_type=$(curl -fsSI --retry 2 --max-time 12 "$origin/index.wasm?release=$release")
grep -qi '^content-type: application/wasm' <<< "$content_type"
printf 'Published and verified %s at %s\n' "$release" "$origin"
