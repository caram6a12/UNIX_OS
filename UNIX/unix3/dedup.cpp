#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <openssl/sha.h>
#include <iterator>

using namespace std;
namespace fs = filesystem;

string sha1(const fs::path& p) {
    ifstream f(p, ios::binary);
    if (!f) return "";

    string data((istreambuf_iterator<char>(f)), istreambuf_iterator<char>());
    if (f.bad()) return "";

    unsigned char md[SHA_DIGEST_LENGTH];

    SHA1(reinterpret_cast<const unsigned char*>(data.data()), data.size(), md);
    return string(reinterpret_cast<char*>(md), SHA_DIGEST_LENGTH);
}

int main(int argc, char** argv) {
    if (argc != 2) {
        cerr << "Использование: " << argv[0] << " <каталог>\n";
        return 1;
    }

    error_code ec;
    if (!fs::is_directory(argv[1], ec)) {
        cerr << "Не каталог: " << argv[1] << "\n";
        return 1;
    }

    map<string, fs::path> seen;
    int total = 0;
    int replaced = 0;

    fs::recursive_directory_iterator it(argv[1], fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        if (it->is_symlink() || !it->is_regular_file()) continue;

        fs::path path = it->path();
        cout << "Файл: " << path << "\n";
        total++;

        string h = sha1(path);
        if (h.empty()) {
            cerr << "Не удалось прочитать: " << path << "\n";
            continue;
        }

        auto found = seen.find(h);
        if (found == seen.end()) {
            seen[h] = path;
            continue;
        }

        const fs::path& keep = found->second;
        error_code e;
        if (fs::equivalent(keep, path, e)) continue;

        fs::path tmp = path;
        tmp += ".dedup_tmp";
        fs::create_hard_link(keep, tmp, e);
        if (e) {
            cerr << "Ошибка link " << path << ": " << e.message() << "\n";
            continue;
        }
        fs::rename(tmp, path, e);
        if (e) {
            cerr << "Ошибка rename " << path << ": " << e.message() << "\n";
            fs::remove(tmp, e);
            continue;
        }

        cout << "Дубликат " << path << " заменён ссылкой на " << keep << "\n";
        replaced++;
    }

    cout << "Найдено файлов: " << total << "\n";
    cout << "Заменено дубликатов: " << replaced << "\n";
    return 0;
}