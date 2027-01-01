#!/bin/bash

set -euo pipefail

if [[ -t 1 && -z "${NO_COLOR:-}" ]]; then
	GREEN='\033[0;32m'
	RED='\033[0;31m'
	YELLOW='\033[0;33m'
	CYAN='\033[0;36m'
	BOLD='\033[1m'
	RESET='\033[0m'
else
	GREEN=''
	RED=''
	YELLOW=''
	CYAN=''
	BOLD=''
	RESET=''
fi

detect_host_platform() {
	case "$(uname -s)" in
		MINGW*|MSYS*|CYGWIN*|Windows_NT) echo "windows" ;;
		Darwin) echo "macos" ;;
		Linux) echo "linux" ;;
		*) echo "linux" ;;
	esac
}

detect_host_arch() {
	case "$(uname -m)" in
		x86_64|amd64) echo "x64" ;;
		arm64|aarch64) echo "arm64" ;;
		*) echo "x64" ;;
	esac
}

CONFIG_NAME="release"
CONFIG_COLOR="$CYAN"
CFLAGS=(-O2)
PLATFORM="$(detect_host_platform)"
ARCH="$(detect_host_arch)"

while [[ $# -gt 0 ]]; do
	case "$1" in
		--debug|-d)
			CONFIG_NAME="debug"
			CONFIG_COLOR="$YELLOW"
			CFLAGS=(-O0 -g)
			shift
			;;
		--release|-r)
			CONFIG_NAME="release"
			CONFIG_COLOR="$CYAN"
			CFLAGS=(-O2)
			shift
			;;
		--platform|-p)
			PLATFORM="${2:-}"
			shift 2
			;;
		--arch|-a)
			ARCH="${2:-}"
			shift 2
			;;
		*)
			echo -e "${YELLOW}Unknown option '$1', ignoring${RESET}"
			shift
			;;
	esac
done

case "$PLATFORM" in
	windows|win)
		PLATFORM="windows"
		BIN_EXT=".exe"
		;;
	linux)
		BIN_EXT=""
		;;
	macos|darwin)
		PLATFORM="macos"
		BIN_EXT=""
		;;
	*)
		echo -e "${YELLOW}Unknown platform '${PLATFORM}', falling back to 'linux'${RESET}"
		PLATFORM="linux"
		BIN_EXT=""
		;;
esac

case "$ARCH" in
	x64|x86_64|amd64)
		ARCH="x64"
		;;
	arm64|aarch64)
		ARCH="arm64"
		;;
	*)
		echo -e "${YELLOW}Unknown architecture '${ARCH}', falling back to 'x64'${RESET}"
		ARCH="x64"
		;;
esac

case "${PLATFORM}:${ARCH}" in
	windows:x64)   TARGET_TRIPLE="x86_64-w64-mingw32" ;;
	windows:arm64) TARGET_TRIPLE="aarch64-w64-mingw32" ;;
	linux:x64)     TARGET_TRIPLE="x86_64-linux-gnu" ;;
	linux:arm64)   TARGET_TRIPLE="aarch64-linux-gnu" ;;
	macos:x64)     TARGET_TRIPLE="x86_64-apple-darwin" ;;
	macos:arm64)   TARGET_TRIPLE="arm64-apple-darwin" ;;
esac

OUTDIR="./bin/${PLATFORM}/${ARCH}/${CONFIG_NAME}"
OUTPUT_BIN="${OUTDIR}/main${BIN_EXT}"

trap 'echo -e "${RED}❌ Build Failed (${CONFIG_NAME} | ${PLATFORM}/${ARCH} -> ${TARGET_TRIPLE})${RESET}"' ERR

echo -e "Building ${BOLD}${CONFIG_COLOR}${CONFIG_NAME}${RESET} configuration for ${BOLD}${PLATFORM}/${ARCH}${RESET} (${TARGET_TRIPLE})..."

mkdir -p "$OUTDIR"

clang --target="$TARGET_TRIPLE" "${CFLAGS[@]}" @compile_flags.txt main.c -o "$OUTPUT_BIN" -lpthread

echo -e "${GREEN}✅ Build Succeeded${RESET} [${PLATFORM}/${ARCH}, ${CONFIG_NAME}] -> ${BOLD}${OUTPUT_BIN}${RESET}"
echo "------------------------"