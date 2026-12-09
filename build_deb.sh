#!/usr/bin/env bash
set -e

PKG_NAME="kwin6-effect-tornado-minimize"
VERSION="1.0.0"
ARCH="amd64"
BUILD_DIR="build"
STAGE_DIR="pkg_stage"
DEB_FILE="${PKG_NAME}_${VERSION}_${ARCH}.deb"
ZIP_FILE="${PKG_NAME}_v${VERSION}_src.zip"

echo "==> Καθαρισμός προηγούμενων builds..."
rm -rf "${BUILD_DIR}" "${STAGE_DIR}" "${DEB_FILE}" "${ZIP_FILE}"

echo "==> Μεταγλώττιση C++ KWin Effect & KCM..."
cmake -B "${BUILD_DIR}" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DKDE_INSTALL_USE_QT_SYS_PATHS=ON
cmake --build "${BUILD_DIR}" -j"$(nproc)"

echo "==> Προετοιμασία δομής πακέτου .deb..."
DESTDIR="$(pwd)/${STAGE_DIR}" cmake --install "${BUILD_DIR}"

mkdir -p "${STAGE_DIR}/DEBIAN"
cat << CONTROL > "${STAGE_DIR}/DEBIAN/control"
Package: ${PKG_NAME}
Version: ${VERSION}
Section: kde
Priority: optional
Architecture: ${ARCH}
Maintainer: luminarysrc <luminarysrc@users.noreply.github.com>
Description: Custom 3D Tornado Funnel Minimize/Unminimize Effect for KDE Plasma 6.8+
 Native C++ OffscreenEffect plugin with KCM configuration module for KWin 6.
CONTROL

dpkg-deb --build --root-owner-group "${STAGE_DIR}" "${DEB_FILE}"
rm -rf "${STAGE_DIR}"

echo "==> Δημιουργία αρχείου .zip πηγαίου κώδικα..."
zip -r "${ZIP_FILE}" . \
    -x "${BUILD_DIR}/*" \
    -x "${DEB_FILE}" \
    -x "${ZIP_FILE}" \
    -x ".git/*"

echo ""
echo "Έτοιμα αρχεία στον φάκελο $(pwd):"
ls -lh "${DEB_FILE}" "${ZIP_FILE}"
