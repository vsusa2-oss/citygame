#!/bin/sh
# Checks the money, inventory and travel rules without Unreal.
set -e
cd "$(dirname "$0")/../.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
${CXX:-c++} -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined -ITests/Native -ISource/CityGame \
	Tests/Native/CityRulesTest.cpp Source/CityGame/CityRules.cpp -o "$out/test"
"$out/test"
