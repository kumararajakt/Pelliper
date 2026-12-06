#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
USE_KDE="${PELLIPER_USE_KDE:-OFF}"
BUILD_DIR="${REPO_ROOT}/build-appimage"
APPDIR="${REPO_ROOT}/AppDir"
OUT_NAME="Pelliper-x86_64.AppImage"
if [[ "${USE_KDE}" == "ON" ]]; then
    OUT_NAME="Pelliper-Kirigami-x86_64.AppImage"
fi

rm -rf "${BUILD_DIR}" "${APPDIR}"
mkdir -p "${BUILD_DIR}" "${APPDIR}/usr/bin" "${APPDIR}/usr/lib" "${APPDIR}/usr/share/applications" "${APPDIR}/usr/share/icons/hicolor/scalable/apps"

cmake -B "${BUILD_DIR}" -S "${REPO_ROOT}" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DPELLIPER_USE_KDE="${USE_KDE}"
cmake --build "${BUILD_DIR}"
DESTDIR="${APPDIR}" cmake --install "${BUILD_DIR}"

cargo build --release --manifest-path "${REPO_ROOT}/daemon/Cargo.toml"
install -Dm755 "${REPO_ROOT}/daemon/target/release/pelliper-daemon" "${APPDIR}/usr/bin/pelliper-daemon"

cp -a "${REPO_ROOT}/packaging/com.pelliper.Pelliper.desktop" "${APPDIR}/com.pelliper.Pelliper.desktop"
cp -a "${REPO_ROOT}/packaging/com.pelliper.Pelliper.svg" "${APPDIR}/com.pelliper.Pelliper.svg"
ln -sf "com.pelliper.Pelliper.svg" "${APPDIR}/.DirIcon"

cat > "${APPDIR}/AppRun" <<'EOF'
#!/usr/bin/env bash
HERE="$(dirname "$(readlink -f "$0")")"
export PATH="${HERE}/usr/bin:${PATH}"
export LD_LIBRARY_PATH="${HERE}/usr/lib:${LD_LIBRARY_PATH:-}"
export QT_PLUGIN_PATH="${HERE}/usr/lib/qt6/plugins:${QT_PLUGIN_PATH:-}"
export QML2_IMPORT_PATH="${HERE}/usr/lib/qt6/qml:${QML2_IMPORT_PATH:-}"
export QTWEBENGINEPROCESS_PATH="${HERE}/usr/lib/qt6/QtWebEngineProcess"
export QTWEBENGINE_RESOURCES_PATH="${HERE}/usr/share/qt6/resources"
export QTWEBENGINE_LOCALES_PATH="${HERE}/usr/share/qt6/translations/qtwebengine_locales"
exec "${HERE}/usr/bin/pelliper" "$@"
EOF
chmod +x "${APPDIR}/AppRun"

if command -v linuxdeploy >/dev/null 2>&1; then
    export QMAKE="$(command -v qmake6 || command -v qmake)"
    export NO_STRIP=1
    linuxdeploy --appdir "${APPDIR}" --plugin qt --output appimage
    GENERATED="$(ls -1 Pelliper*.AppImage 2>/dev/null | head -n1 || true)"
    if [[ -n "${GENERATED}" && "${GENERATED}" != "${OUT_NAME}" ]]; then
        mv "${GENERATED}" "${REPO_ROOT}/${OUT_NAME}"
    elif [[ -f "${GENERATED}" ]]; then
        mv "${GENERATED}" "${REPO_ROOT}/${OUT_NAME}"
    fi
elif command -v appimagetool >/dev/null 2>&1; then
    ARCH=x86_64 appimagetool "${APPDIR}" "${REPO_ROOT}/${OUT_NAME}"
else
    echo "Error: neither linuxdeploy nor appimagetool found in PATH" >&2
    exit 1
fi

echo "Built ${REPO_ROOT}/${OUT_NAME}"
