# Bản lưu cấu hình và các bản cài phụ thuộc

`inventory.gpg.b64` chứa một tệp tar mã hóa bằng cùng khóa khôi phục của dự án. Bên trong có `inventory.json.gz` và `local-settings.tar.gz`.

```bash
set -euo pipefail
key="$HOME/Documents/Survivor-io-khoa-khoi-phuc-20261201-dbf218.key"
mkdir related-restore
base64 -d related/inventory.gpg.b64 > related-restore/inventory.gpg
(cd related-restore && printf '%s  %s\n' '10783f6e2799148873746ed9b4c20078e3b84916bb9604edcf81f33459fc4c36' inventory.gpg | sha256sum -c -)
gpg --batch --pinentry-mode loopback --passphrase-file "$key" --decrypt related-restore/inventory.gpg | tar -xf - -C related-restore
```

Trong `inventory.json.gz`, mỗi bộ Ghidra, Temurin JDK và scrcpy có URL phát hành chính thức, SHA-256 của gói cài, danh mục file cài trên máy, quyền truy cập và thông tin liên kết. `local-settings.tar.gz` giữ các file Ghidra tạo hoặc sửa sau ngày phát hành, cùng cấu hình và các khóa cục bộ của môi trường Android. Khi khôi phục, cài đúng gói phát hành vào thư mục ghi trong danh mục rồi khôi phục các file cục bộ cần thiết.

Danh mục `sdk_copy` và `android_cli` ghi đường dẫn các bản trùng đã đối chiếu SHA-256 trên máy. `fixture` ghi mã kiểm tra và thông tin của tệp ZIP dẫn xuất. Đối với `fixture`, khôi phục file thư viện tham chiếu ở `copy_from` từ [bản lưu dữ liệu Android gốc](../archives/android-assets/README.md). Bản sao phụ này phụ thuộc vào những file nguồn được chỉ rõ. Mã đang sửa trong bản làm việc firenow_patcher và cây nghiên cứu survivor-re vẫn ở trên máy.
