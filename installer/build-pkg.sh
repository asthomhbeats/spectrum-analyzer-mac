#!/bin/sh
# uso: build-pkg.sh <carpeta con el .vst3 y el .component> <salida.pkg>
set -e
src=$1; out=$2; work=$(mktemp -d)
mkdir -p "$work/root/VST3" "$work/root/Components"
ditto "$src/Spectrum Analyzer.vst3" "$work/root/VST3/Spectrum Analyzer.vst3"
ditto "$src/Spectrum Analyzer.component" "$work/root/Components/Spectrum Analyzer.component"

# sin esto, el instalador puede "reubicar" el plugin sobre otra copia que encuentre en el disco
pkgbuild --analyze --root "$work/root" "$work/components.plist"
i=0
while /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" "$work/components.plist" 2>/dev/null; do
    i=$((i+1))
done
chmod +x installer/scripts/postinstall
pkgbuild --root "$work/root" --component-plist "$work/components.plist" \
    --scripts installer/scripts --identifier com.sevenphases.spectrumanalyzer.pkg \
    --version 1.0.9 --install-location /Library/Audio/Plug-Ins "$out"
