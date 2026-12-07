.PHONY: all clean sysmodule overlay dist docker-build release-zip

all: sysmodule overlay dist

sysmodule:
	$(MAKE) -C sysmodule

overlay:
	$(MAKE) -C overlay

dist: sysmodule overlay
	mkdir -p dist/atmosphere/contents/00FF0000636563FF/flags
	mkdir -p dist/atmosphere/exefs_patches/nx-cec-vi
	mkdir -p dist/switch/.overlays
	mkdir -p dist/config/nx-cec/lang
	cp sysmodule/nx-cec.nsp dist/atmosphere/contents/00FF0000636563FF/exefs.nsp
	touch dist/atmosphere/contents/00FF0000636563FF/flags/boot2.flag
	printf '%s\n' '{' '  "name": "CecPilot",' '  "tid": "00FF0000636563FF",' '  "requires_reboot": true' '}' > dist/atmosphere/contents/00FF0000636563FF/toolbox.json
	cp overlay/cecpilot.ovl dist/switch/.overlays/cecpilot.ovl
	cp patches/nx-cec-vi/README.txt dist/atmosphere/exefs_patches/nx-cec-vi/README.txt
	cp patches/nx-cec-vi/B259CAB3BE7CD0DDEFB2B50150EB4AA818B4AE72.ips dist/atmosphere/exefs_patches/nx-cec-vi/
	cp patches/nx-cec-vi/B259CAB3BE7CD0DDEFB2B50150EB4AA818B4AE72000000000000000000000000.ips dist/atmosphere/exefs_patches/nx-cec-vi/
	cp patches/nx-cec-vi/vi_patch.json dist/config/nx-cec/vi_patch.json
	cp overlay/lang/en.json overlay/lang/ru.json dist/config/nx-cec/lang/
	@echo "Done: copy dist/ to SD root"

release-zip: dist
	rm -f CecPilot-sdout.zip
	cd dist && zip -r ../CecPilot-sdout.zip .
	@echo "Wrote CecPilot-sdout.zip"

clean:
	$(MAKE) -C sysmodule clean
	$(MAKE) -C overlay clean
	rm -rf dist CecPilot-sdout.zip

# Build via Docker (devkitPro)
docker-build:
	docker run --rm -v "$(CURDIR):/src" -w /src devkitpro/devkita64:latest bash -lc "git config --global --add safe.directory /src && make clean && make all && make release-zip"
