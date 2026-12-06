SHELL := /bin/bash

.PHONY: run run-dbg init

run: main input.txt
	./$< input.txt

run-dbg: main-dbg input.txt
	./$< input.txt

main: main.c
	bear -- clang $< -lm -std=c23 -o $@ -Wall -Wextra -pedantic -O3 -DTIME_IT

main-dbg: main.c
	bear -- clang $< -lm -std=c23 -o $@ -Wall -Wextra -pedantic -ggdb

init:
	@set -e; \
	DAY_PATH=$$(basename "$$(pwd)"); \
	SESSION=$$(cat .session); \
	NUMBER=$${DAY_PATH##*-}; \
	curl --fail --location \
		-b "session=$$SESSION" \
		"https://adventofcode.com/2026/day/$$((10#$$NUMBER))/input" \
		-o input.txt

input.txt:
	$(MAKE) init
