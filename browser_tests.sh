#!/bin/sh

set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
CONFIG="$ROOT/config/YupiConfig.conf"
PORT=18082
BASE_URL="http://127.0.0.1:$PORT"
TEST_CONFIG=$(mktemp /tmp/webserv-browser.XXXXXX.conf)
SERVER_LOG=$(mktemp)
BODY=$(mktemp)
trap 'rm -f "$TEST_CONFIG" "$SERVER_LOG" "$BODY"; kill "$SERVER_PID" 2>/dev/null || true' EXIT

sed "s/listen                  8080;/listen                  $PORT;/" "$CONFIG" >"$TEST_CONFIG"
rm -f "$ROOT/public/upload/post_body"

"$ROOT/webserv" "$TEST_CONFIG" >"$SERVER_LOG" 2>&1 &
SERVER_PID=$!

for attempt in 1 2 3 4 5; do
    if curl --silent --fail "$BASE_URL/" >/dev/null 2>&1; then
        break
    fi
    sleep 1
done

request_status() {
    method=$1
    path=$2
    if [ "$method" = "POST" ]; then
        body=${3-}
        printf '%s' "$body" | curl --silent --show-error --output /dev/null \
            --write-out '%{http_code}' -X POST -H 'Content-Type: text/plain' \
            --data-binary @- "$BASE_URL$path"
    else
        curl --silent --show-error --output /dev/null --write-out '%{http_code}' \
            -X "$method" "$BASE_URL$path"
    fi
}

assert_status() {
    expected=$1
    method=$2
    path=$3
    actual=$(request_status "$method" "$path" "${4-}")
    if [ "$actual" != "$expected" ]; then
        printf 'FAIL: %s %s -> expected %s, got %s\n' "$method" "$path" "$expected" "$actual" >&2
        exit 1
    fi
    printf 'PASS: %s %s -> %s\n' "$method" "$path" "$actual"
}

assert_status 200 GET /
assert_status 200 GET /test.html
assert_status 301 GET /directory
assert_status 200 GET /directory/
assert_status 200 GET /directory/youpi.bad_extension
assert_status 404 GET /directory/does-not-exist
assert_status 405 HEAD /
assert_status 405 POST / ""
assert_status 201 POST /post_body "created by browser test"
assert_status 201 POST /post_body "duplicate"
assert_status 200 DELETE /post_body
assert_status 404 DELETE /post_body
assert_status 200 POST /directory/youpi.bla "cgi browser test"
printf '%101s' '' >"$BODY"
actual=$(curl --silent --show-error --output /dev/null --write-out '%{http_code}' \
    -X POST -H 'Content-Type: text/plain' --data-binary "@$BODY" "$BASE_URL/post_body")
if [ "$actual" != "413" ]; then
    printf 'FAIL: POST /post_body (101 bytes) -> expected 413, got %s\n' "$actual" >&2
    exit 1
fi
printf 'PASS: POST /post_body (101 bytes) -> 413\n'
assert_status 405 DELETE /directory/
assert_status 404 GET '/%2e%2e/%2e%2e/etc/passwd'
assert_status 501 OPTIONS /

echo "all browser tests passed"
