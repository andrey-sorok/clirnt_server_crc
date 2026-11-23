mkdir build
cmake -S . -B build
cmake --build build

# ==== Сборка через Conan (подтягивает criptolib и openssl) ====
conan install . --build=missing -s build_type=Release
cmake --preset conan-release
cmake --build --preset conan-release

# ==== Запуск (из корня проекта, чтобы нашёлся каталог pki/) ====
./build/Release/client_server_app -s 9000
./build/Release/client_server_app -c 127.0.0.1 9000 file.txt

# ==== TLS / mTLS ====
# Соединение оборачивается в TlsTransport (реализация ITransport поверх criptolib).
# Клиент проверяет сертификат сервера (CA + CRL + имя/IP из SAN),
# сервер требует и проверяет сертификат клиента (mTLS).
# Сертификаты и ключи лежат в каталоге pki/ (ca, server, client).
