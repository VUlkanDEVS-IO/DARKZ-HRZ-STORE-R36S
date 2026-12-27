BUILD ?= build
.PHONY: all configure clean test package
all: configure
	cmake --build $(BUILD) -j2
configure:
	cmake -S . -B $(BUILD) -DCMAKE_BUILD_TYPE=Release
test: all
	ctest --test-dir $(BUILD) --output-on-failure
clean:
	rm -rf $(BUILD)
package: all
	./scripts/package.sh
