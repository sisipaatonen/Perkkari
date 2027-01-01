# The commands of CLAUDE.md. `build` and `validate` need a Mac with Apple silicon.
.PHONY: build test validate listen pkg

JOBS := $(shell getconf _NPROCESSORS_ONLN)
AU   := build/Perkkari_artefacts/Release/AU/Perkkari.component
HOME_AU := $(HOME)/Library/Audio/Plug-Ins/Components/Perkkari.component

build:
	cmake -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build -j$(JOBS)
ifeq ($(shell uname),Darwin)
	mkdir -p "$(dir $(HOME_AU))"
	rsync -a --delete "$(AU)/" "$(HOME_AU)/"
	killall -9 AudioComponentRegistrar 2>/dev/null || true
endif

test:
	ctest --test-dir build --output-on-failure -j$(JOBS)

validate:
	tools/validate.sh

listen:
	@echo "There is nothing to rate yet. Phase 1 adds the sounds and the listening page." && exit 1

pkg:
	installer/build_pkg.sh "$(AU)" dist
