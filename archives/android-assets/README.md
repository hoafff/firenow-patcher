# Khôi phục dữ liệu gốc và bộ Android CLI

Bản mã hóa lưu nguyên hai file nguyên bản dưới `.gemini/antigravity/scratch/survivor-re/v5.4.1/extracted` cùng thư mục Android CLI `e4b2aa79d9db0d5359271640f49dd829b8ace37b` dưới `.local/share/survivor-lab/android-user/cli/bundles` trong thư mục người dùng. Bản lưu có 164 file thường. Việc khôi phục bộ dữ liệu này cũng cung cấp file `copy_from` của mục `fixture` trong danh mục `related`.

Chạy trong thư mục gốc của bản clone, với một thư mục đích trống.

```bash
set -euo pipefail
key="$HOME/Documents/Survivor-io-khoa-khoi-phuc-20261201-dbf218.key"
sha256sum -c archives/android-assets/SHA256SUMS
cat archives/android-assets/part-*.gpg > android-assets.tar.zst.gpg
sha256sum -c archives/android-assets/ARCHIVE.sha256
mkdir restore-android-assets
gpg --batch --pinentry-mode loopback --passphrase-file "$key" --decrypt android-assets.tar.zst.gpg | zstd -dc | tar --acls --xattrs -xf - -C restore-android-assets
```
