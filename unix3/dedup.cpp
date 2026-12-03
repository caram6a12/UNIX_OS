#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <openssl/evp.h>

namespace fs = std::filesystem;

struct Kept {
    fs::path path;
    dev_t dev;
    ino_t ino;
};


static bool hash_file(const fs::path& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;

    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr);

    char buf[65536];
    while (f.read(buf, sizeof buf) || f.gcount() > 0)
        EVP_DigestUpdate(ctx, buf, static_cast<size_t>(f.gcount()));
    bool ok = f.eof();

    unsigned char md[EVP_MAX_MD_SIZE];
    unsigned len = 0;
    EVP_DigestFinal_ex(ctx, md, &len);
    EVP_MD_CTX_free(ctx);
    if (!ok) return false;

    static const char* hex = "0123456789abcdef";
    out.clear();
    for (unsigned i = 0; i < len; i++) {
        out += hex[md[i] >> 4];
        out += hex[md[i] & 15];
    }
    return true;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Использование: " << argv[0] << " <каталог>\n";
        return 1;
    }
    fs::path root = argv[1];
    std::error_code ec;
    if (!fs::is_directory(root, ec)) {
        std::cerr << "Не каталог: " << root << "\n";
        return 1;
    }

    std::vector<fs::path> files;
    fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (fs::is_regular_file(it->symlink_status(e2)))
            files.push_back(it->path());
    }
    std::cout << "Найдено файлов: " << files.size() << "\n";

    std::map<std::string, Kept> seen;
    size_t replaced = 0;

    for (const auto& path : files) {
        struct stat st;
        if (lstat(path.c_str(), &st) != 0) continue;

        std::string h;
        if (!hash_file(path, h)) {
            std::cerr << "Не удалось прочитать: " << path << "\n";
            continue;
        }

        auto found = seen.find(h);
        if (found == seen.end()) {
            seen[h] = {path, st.st_dev, st.st_ino};
            continue;
        }

        const Kept& keep = found->second;
        if (keep.dev == st.st_dev && keep.ino == st.st_ino)
            continue;                       // уже одна и та же жёсткая ссылка
        if (keep.dev != st.st_dev) {
            std::cerr << "Другая ФС, пропуск: " << path << "\n";
            continue;                       // между ФС жёсткие ссылки невозможны
        }
        fs::path tmp = path;
        tmp += ".dedup_tmp";

        std::error_code e;
        fs::create_hard_link(keep.path, tmp, e);
        if (e) {
            std::cerr << "Ошибка link " << path << ": " << e.message() << "\n";
            continue;
        }
        fs::rename(tmp, path, e);
        if (e) {
            std::cerr << "Ошибка rename " << path << ": " << e.message() << "\n";
            fs::remove(tmp, e);
            continue;
        }
        std::cout << path << " -> " << keep.path << "\n";
        replaced++;
    }

    std::cout << "Заменено дубликатов: " << replaced << "\n";
    return 0;
}