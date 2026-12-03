ALL=build/ compile_commands.json

.SUFFIXES:
.PHONY: clean all run build/bin/NBodySim.bin

run: build/bin/NBodySim.bin
	$<

build/bin/NBodySim.bin: | build/
	cmake --build build --target NBodySim

build/: src/
	cmake -G "Ninja" -B build -DCMAKE_CXX_FLAGS="-std=gnu++20"

compile_commands.json: | build/
	ln -s build/compile_commands.json .

all: $(ALL)

clean:
	rm -rf $(ALL) dependencies/
