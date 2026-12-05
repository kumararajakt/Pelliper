#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build-cutefish-appimage"
APPDIR="${BUILD_DIR}/PelliperCutefish.AppDir"
OUT_APPIMAGE="${ROOT_DIR}/Pelliper-Cutefish-x86_64.AppImage"

echo "==> Building pelliper-cutefish (Release)"
cmake -S "${ROOT_DIR}/frontends/cutefish" -B "${BUILD_DIR}/cmake" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "${BUILD_DIR}/cmake"

echo "==> Building pelliper-daemon (Release)"
cargo build --release --manifest-path "${ROOT_DIR}/daemon/Cargo.toml"

echo "==> Assembling AppDir at ${APPDIR}"
rm -rf "${APPDIR}"
DESTDIR="${APPDIR}" cmake --install "${BUILD_DIR}/cmake"
install -Dm755 "${ROOT_DIR}/daemon/target/release/pelliper-daemon" "${APPDIR}/usr/bin/pelliper-daemon"

# Bundle Cutefish Toolkit and litehtml shared libraries
mkdir -p "${APPDIR}/usr/lib"
for lib in \
    /usr/lib/libcutefish-toolkit.so* \
    /usr/lib/libcutefish-toolkit-base.so* \
    /usr/lib/liblitehtml.so*; do
    if [[ -e "${lib}" ]]; then
        cp -a "${lib}" "${APPDIR}/usr/lib/"
    fi
done

# Top-level AppDir desktop, icon, and AppRun
cp "${APPDIR}/usr/share/applications/com.pelliper.PelliperCutefish.desktop" "${APPDIR}/com.pelliper.PelliperCutefish.desktop"
cp "${APPDIR}/usr/share/icons/hicolor/scalable/apps/com.pelliper.PelliperCutefish.svg" "${APPDIR}/com.pelliper.PelliperCutefish.svg"

cat > "${APPDIR}/AppRun" <<'EOF'
#!/usr/bin/env bash
HERE="$(dirname "$(readlink -f "$0")")"
export PATH="${HERE}/usr/bin:${PATH}"
export LD_LIBRARY_PATH="${HERE}/usr/lib:${LD_LIBRARY_PATH:-}"
export XDG_DATA_DIRS="${HERE}/usr/share:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
exec "${HERE}/usr/bin/pelliper-cutefish" "$@"
EOF
chmod +x "${APPDIR}/AppRun"

if command -v appimagetool >/dev/null 2>&1; then
    echo "==> Packaging ${OUT_APPIMAGE}"
    ARCH=x86_64 appimagetool "${APPDIR}" "${OUT_APPIMAGE}"
    echo "Done: ${OUT_APPIMAGE}"
else
    echo "AppDir assembled at: ${APPDIR}"
    echo "Note: 'appimagetool' not found in PATH. Install appimagetool and run:"
    echo "  ARCH=x86_64 appimagetool \"${APPDIR}\" \"${OUT_APPIMAGE}\""
fi
