# The commands of CLAUDE.md. `build` and `validate` need a Mac with Apple silicon.
.PHONY: build test validate listen pkg

PYTHON ?= python3
CONFIGURE := cmake -B build -DCMAKE_BUILD_TYPE=Release -DPython3_EXECUTABLE="$(shell command -v $(PYTHON))"
JOBS := $(shell getconf _NPROCESSORS_ONLN)
AU   := build/Perkkari_artefacts/Release/AU/Perkkari.component
HOME_AU := $(HOME)/Library/Audio/Plug-Ins/Components/Perkkari.component

build:
	$(CONFIGURE)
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
	$(CONFIGURE)
	cmake --build build --target PerkkariRender -j$(JOBS)
	$(PYTHON) tools/listen/build_page.py --render build/perkkari-render --out listening/phase-1.html

pkg:
	installer/build_pkg.sh "$(AU)" dist
