# Sao lưu Survivor.io trên máy hoaff

Bản sao ngày 01/12/2026 giữ nguyên cây thư mục `Documents/Survivor-io`, gồm lịch sử Git của repo lồng, các thay đổi chưa commit, dữ liệu làm việc và kết quả. Có 1.921 file thường. Mười ba Unix socket tạm thời do ứng dụng tạo khi chạy được bỏ qua. Các phần trong `archives/survivor-io` ghép thành một tệp OpenPGP đối xứng, bên trong là tar nén Zstandard.

## Khôi phục trên Linux

Clone nhánh `backup/survivor-io-20261201` rồi chạy các lệnh dưới đây tại gốc bản clone. Chọn một thư mục đích trống. GnuPG đọc khóa từ file người sở hữu giữ riêng. Sao lưu thêm file khóa ở nơi tin cậy trước khi thay máy hoặc cài lại hệ điều hành.

```bash
set -euo pipefail
key="$HOME/Documents/Survivor-io-khoa-khoi-phuc-20261201-dbf218.key"
sha256sum -c SHA256SUMS
cat archives/survivor-io/part-*.gpg > survivor-io.tar.zst.gpg
sha256sum -c ARCHIVE.sha256
mkdir restore
gpg --batch --pinentry-mode loopback --passphrase-file "$key" --decrypt survivor-io.tar.zst.gpg | zstd -dc | tar --acls --xattrs -xf - -C restore
```

Dữ liệu dự án sẽ nằm trong `restore/Documents/Survivor-io`.

## Các phần đi kèm

- [Dữ liệu Android gốc và bộ Android CLI](archives/android-assets/README.md) gồm hai tệp nguyên bản của game và một bộ runtime để cài lại.
- [Cấu hình và danh sách phụ thuộc](related/README.md) có số phiên bản, mã kiểm tra và các file cấu hình cục bộ cần cho những bộ công cụ đã dọn.

Bản làm việc `firenow_patcher` tiếp tục được giữ trên máy cùng các file đang sửa. Bộ Android SDK đang được Capybara Panel và VirtualMaster sử dụng cũng được giữ ở vị trí đang dùng.
