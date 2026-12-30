#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
USE_KDE="${PELLIPER_USE_KDE:-OFF}"
OUT_DIR="${OUT_DIR:-${REPO_ROOT}/packaging/debian}"
BUILD_DIR="${REPO_ROOT}/build-deb"
PKG_ROOT="${BUILD_DIR}/pkgroot"
ARCH="$(dpkg --print-architecture)"

if [[ -n "${PELLIPER_VERSION:-}" ]]; then
    RAW_VERSION="${PELLIPER_VERSION}"
elif git -C "${REPO_ROOT}" describe --tags --abbrev=0 >/dev/null 2>&1; then
    RAW_VERSION="$(git -C "${REPO_ROOT}" describe --tags --abbrev=0)"
elif [[ -f "${REPO_ROOT}/packaging/arch/PKGBUILD" ]]; then
    RAW_VERSION="$(sed -n 's/^pkgver=//p' "${REPO_ROOT}/packaging/arch/PKGBUILD" | head -n1)"
else
    RAW_VERSION="0.1.0"
fi

# Strip leading 'v' and ensure Debian-compatible version string
VERSION="${RAW_VERSION#v}"
VERSION="${VERSION//_/-}"
if [[ ! "${VERSION}" =~ ^[0-9] ]]; then
    VERSION="0.0.0+${VERSION}"
fi

if [[ "${USE_KDE}" == "ON" ]]; then
    PKG_NAME="pelliper-kirigami"
    SHORT_DESC="Independent Qt/Kirigami email client backed by pelliper-daemon"
    CONFLICTS="pelliper"
    REPLACES="pelliper"
    PROVIDES="pelliper"
else
    PKG_NAME="pelliper"
    SHORT_DESC="Independent pure Qt 6 email client backed by pelliper-daemon"
    CONFLICTS="pelliper-kirigami"
    REPLACES="pelliper-kirigami"
    PROVIDES=""
fi

rm -rf "${BUILD_DIR}"
mkdir -p "${BUILD_DIR}/cmake" "${PKG_ROOT}/DEBIAN" "${OUT_DIR}"

cmake -B "${BUILD_DIR}/cmake" -S "${REPO_ROOT}" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DPELLIPER_USE_KDE="${USE_KDE}"
cmake --build "${BUILD_DIR}/cmake"
DESTDIR="${PKG_ROOT}" cmake --install "${BUILD_DIR}/cmake"

cargo build --release \
    --manifest-path "${REPO_ROOT}/daemon/Cargo.toml" \
    --target-dir "${BUILD_DIR}/daemon-target"
install -Dm755 "${BUILD_DIR}/daemon-target/release/pelliper-daemon" \
    "${PKG_ROOT}/usr/bin/pelliper-daemon"

strip --strip-unneeded "${PKG_ROOT}/usr/bin/"* 2>/dev/null || true

# Resolve shared library dependencies dynamically via dpkg-shlibdeps
mkdir -p "${BUILD_DIR}/shlibs/debian"
cat > "${BUILD_DIR}/shlibs/debian/control" <<EOF
Source: ${PKG_NAME}

Package: ${PKG_NAME}
Architecture: ${ARCH}
EOF

SHLIBS_DEPS="$(cd "${BUILD_DIR}/shlibs" && dpkg-shlibdeps -O "${PKG_ROOT}/usr/bin/"* | sed -n 's/^shlibs:Depends=//p')"

RUNTIME_DEPS="qml6-module-qtqml, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-dialogs, qml6-module-qtquick-layouts, qml6-module-qtquick-templates, qml6-module-qtquick-window, qml6-module-qt-labs-platform, qml6-module-qtwebengine, qt6-svg-plugins, ca-certificates, hicolor-icon-theme"
if [[ "${USE_KDE}" == "ON" ]]; then
    RUNTIME_DEPS="${RUNTIME_DEPS}, qml6-module-org-kde-kirigami, qml6-module-org-kde-desktop"
fi

if [[ -n "${SHLIBS_DEPS}" ]]; then
    DEPENDS="${SHLIBS_DEPS}, ${RUNTIME_DEPS}"
else
    DEPENDS="${RUNTIME_DEPS}"
fi

INSTALLED_SIZE="$(du -sk "${PKG_ROOT}/usr" | awk '{print $1}')"

{
    echo "Package: ${PKG_NAME}"
    echo "Version: ${VERSION}"
    echo "Section: mail"
    echo "Priority: optional"
    echo "Architecture: ${ARCH}"
    echo "Maintainer: Pelliper Contributors <https://github.com/kumararajakt/pelliper>"
    echo "Homepage: https://github.com/kumararajakt/pelliper"
    echo "Installed-Size: ${INSTALLED_SIZE}"
    echo "Depends: ${DEPENDS}"
    echo "Recommends: hunspell"
    if [[ -n "${PROVIDES}" ]]; then
        echo "Provides: ${PROVIDES}"
    fi
    echo "Conflicts: ${CONFLICTS}"
    echo "Replaces: ${REPLACES}"
    echo "Description: ${SHORT_DESC}"
    echo " Pelliper is an independent Qt 6 / QML desktop email, calendar, and contacts"
    echo " suite backed by the Rust pelliper-daemon."
} > "${PKG_ROOT}/DEBIAN/control"

cat > "${PKG_ROOT}/DEBIAN/postinst" <<'EOF'
#!/bin/sh
set -e
if [ "$1" = "configure" ]; then
    if command -v update-desktop-database >/dev/null 2>&1; then
        update-desktop-database -q /usr/share/applications || true
    fi
    if command -v gtk-update-icon-cache >/dev/null 2>&1; then
        gtk-update-icon-cache -q -t -f /usr/share/icons/hicolor || true
    fi
fi
EOF

cat > "${PKG_ROOT}/DEBIAN/postrm" <<'EOF'
#!/bin/sh
set -e
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database -q /usr/share/applications || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q -t -f /usr/share/icons/hicolor || true
fi
EOF

chmod 0755 "${PKG_ROOT}/DEBIAN/postinst" "${PKG_ROOT}/DEBIAN/postrm"

OUT_FILE="${OUT_DIR}/${PKG_NAME}_${VERSION}_${ARCH}.deb"
dpkg-deb --root-owner-group --build "${PKG_ROOT}" "${OUT_FILE}"
dpkg-deb --info "${OUT_FILE}"
echo "Built ${OUT_FILE}"
