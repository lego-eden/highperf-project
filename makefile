ALL=build/ compile_commands.json

.SUFFIXES:
.PHONY: wipe clean all run crashlog build/bin/NBodySim.bin

run: build/bin/NBodySim.bin
	$<

crashlog:
	@sleep 1
	@python3 -c 'import json,glob,os; f=max(glob.glob(os.path.expanduser("~/Library/Logs/DiagnosticReports/NBodySim.bin*.ips")),key=os.path.getmtime); s=open(f).read(); d=json.loads(s[s.find("\n")+1:]); e=d["exception"]; print("\n%s — %s\n" % (e["signal"], e.get("subtype",""))); [print("  #%d  %s  (%s:%s)" % (i, fr.get("symbol","?"), fr.get("sourceFile","?"), fr.get("sourceLine","?"))) for i,fr in enumerate(d["threads"][d["faultingThread"]]["frames"])]'

build/bin/NBodySim.bin: | build/
	cmake --build build --target NBodySim

build/: src/
	cmake -G "Ninja" -B build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-std=gnu++20"

compile_commands.json: | build/
	ln -s build/compile_commands.json .

all: $(ALL)

clean:
	cmake --build build --target clean

wipe:
	rm -rf $(ALL) dependencies/