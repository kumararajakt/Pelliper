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
mkdir -p "${BUILD_DIR}" "${APPDIR}/usr/bin" "${APPDIR}/usr/lib/qt6" \
    "${APPDIR}/usr/share/qt6" "${APPDIR}/usr/share/applications" \
    "${APPDIR}/usr/share/icons/hicolor/scalable/apps"

cmake -B "${BUILD_DIR}" -S "${REPO_ROOT}" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DPELLIPER_USE_KDE="${USE_KDE}"
cmake --build "${BUILD_DIR}"
DESTDIR="${APPDIR}" cmake --install "${BUILD_DIR}"

cargo build --release --manifest-path "${REPO_ROOT}/daemon/Cargo.toml"
install -Dm755 "${REPO_ROOT}/daemon/target/release/pelliper-daemon" "${APPDIR}/usr/bin/pelliper-daemon"

# Bundle Qt6 plugins & QML modules
if [[ -d /usr/lib/qt6/plugins ]]; then
    cp -a /usr/lib/qt6/plugins "${APPDIR}/usr/lib/qt6/"
fi
if [[ -d /usr/lib/qt6/qml ]]; then
    mkdir -p "${APPDIR}/usr/lib/qt6/qml"
    for mod in QtQuick QtQml QtCore QtWebEngine; do
        if [[ -d "/usr/lib/qt6/qml/${mod}" ]]; then
            cp -a "/usr/lib/qt6/qml/${mod}" "${APPDIR}/usr/lib/qt6/qml/"
        fi
    done
    if [[ "${USE_KDE}" == "ON" && -d /usr/lib/qt6/qml/org/kde ]]; then
        mkdir -p "${APPDIR}/usr/lib/qt6/qml/org"
        cp -a /usr/lib/qt6/qml/org/kde "${APPDIR}/usr/lib/qt6/qml/org/"
    fi
fi
if [[ -x /usr/lib/qt6/QtWebEngineProcess ]]; then
    cp -a /usr/lib/qt6/QtWebEngineProcess "${APPDIR}/usr/lib/qt6/"
fi
if [[ -d /usr/share/qt6/resources ]]; then
    cp -a /usr/share/qt6/resources "${APPDIR}/usr/share/qt6/"
fi
if [[ -d /usr/share/qt6/translations ]]; then
    cp -a /usr/share/qt6/translations "${APPDIR}/usr/share/qt6/"
fi

# Bundle non-core shared library dependencies
copy_deps() {
    local bin="$1"
    ldd "$bin" 2>/dev/null | awk '/=> \// {print $3}' | while read -r lib; do
        local base
        base="$(basename "$lib")"
        case "$base" in
            libc.so*|libm.so*|libdl.so*|libpthread.so*|librt.so*|libresolv.so*|\
            libstdc++.so*|libgcc_s.so*|ld-linux*|libGL*|libEGL*|libGLES*|\
            libvulkan*|libwayland*|libX11*|libXext*|libXrender*|libXi*|\
            libXfixes*|libXdamage*|libXrandr*|libXcursor*|libxcb*|libdrm*|\
            libgbm*|libfontconfig*|libfreetype*|libharfbuzz*|libexpat*|\
            libz.so*|libglib-2.0*|libgobject-2.0*|libgio-2.0*|libdbus-1*)
                continue
                ;;
        esac
        if [[ -f "$lib" && ! -e "${APPDIR}/usr/lib/${base}" ]]; then
            cp -L "$lib" "${APPDIR}/usr/lib/${base}" || true
        fi
    done
}

copy_deps "${APPDIR}/usr/bin/pelliper"
copy_deps "${APPDIR}/usr/bin/pelliper-daemon"
if [[ -x "${APPDIR}/usr/lib/qt6/QtWebEngineProcess" ]]; then
    copy_deps "${APPDIR}/usr/lib/qt6/QtWebEngineProcess"
fi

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

ARCH=x86_64 appimagetool --no-appstream "${APPDIR}" "${REPO_ROOT}/${OUT_NAME}"
echo "Built ${REPO_ROOT}/${OUT_NAME}"
