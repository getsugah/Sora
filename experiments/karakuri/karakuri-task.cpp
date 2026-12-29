// sora-karakuri-task : travaux internes de Karakuri, dans un processus à part (un fichier piégé
// ne peut pas faire tomber le shell). Sans Qt.
//   extract ARCHIVE DOSSIER   extraction sûre (libarchive) dans un dossier vide
//   compress FORMAT ENTRÉE SORTIE   tar.zst, tar.gz, zip ou 7z, d'un fichier ou d'un dossier
//   vulkan   carte graphique Vulkan utilisable (pas un rendu logiciel)
// Sortie : « progress=0.42 » au fil du travail. Codes : 0 réussite, 1 erreur, 3 archive démesurée,
// 4 archive protégée par mot de passe, 5 rien d'utilisable (vulkan).
#include <archive.h>
#include <archive_entry.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static void progress(double value) {
    static int last = -1;
    const int now = int(value * 100);
    if (now == last) return;
    last = now;
    std::printf("progress=%.2f\n", value);
    std::fflush(stdout);
}

// Chemin relatif sans « .. » ni racine ; vide s'il est refusé.
static std::string safeRelative(const char *raw) {
    if (!raw || !*raw || raw[0] == '/') return {};
    fs::path out;
    for (const auto &part : fs::path(raw)) {
        const std::string s = part.string();
        if (s.empty() || s == ".") continue;
        if (s == "..") return {};
        out /= part;
    }
    return out.string();
}
// Cible d'un lien : doit rester dans le dossier d'extraction.
static bool safeLink(const std::string &entry, const char *target) {
    if (!target || !*target || target[0] == '/') return false;
    int depth = 0;
    for (const auto &part : fs::path(entry).parent_path()) if (part != ".") ++depth;
    for (const auto &part : fs::path(target)) {
        const std::string s = part.string();
        if (s == "..") { if (--depth < 0) return false; }
        else if (!s.empty() && s != ".") ++depth;
    }
    return true;
}

static int extract(const char *input, const char *into) {
    struct stat st{};
    if (stat(input, &st) != 0) return 1;
    // Limites : place libre moins 512 Mio ; au-delà de 1 Gio, pas plus de 200 fois la taille de
    // l'archive (bombe de décompression) ; 500 000 éléments au plus.
    struct statvfs vfs{};
    unsigned long long room = statvfs(into, &vfs) == 0 ? (unsigned long long)vfs.f_bavail * vfs.f_frsize : 0;
    room = room > (512ull << 20) ? room - (512ull << 20) : 0;
    const unsigned long long ratio = std::max<unsigned long long>(1ull << 30, (unsigned long long)st.st_size * 200);
    unsigned long long limit = std::min(room, ratio);
    if (const char *forced = getenv("SORA_KARAKURI_LIMIT")) limit = std::min(limit, std::strtoull(forced, nullptr, 10));  // essais

    // Chemins relatifs depuis le dossier d'extraction (les chemins absolus sont refusés).
    const std::string archivePath = fs::absolute(input).string();
    if (chdir(into) != 0) return 1;
    archive *a = archive_read_new();
    archive_read_support_filter_all(a);
    archive_read_support_format_all(a);
    if (archive_read_open_filename(a, archivePath.c_str(), 1 << 16) != ARCHIVE_OK) {
        std::fprintf(stderr, "%s\n", archive_error_string(a));
        archive_read_free(a);
        return 1;
    }
    archive *disk = archive_write_disk_new();
    archive_write_disk_set_options(disk, ARCHIVE_EXTRACT_TIME | ARCHIVE_EXTRACT_SECURE_SYMLINKS | ARCHIVE_EXTRACT_SECURE_NODOTDOT
                                             | ARCHIVE_EXTRACT_SECURE_NOABSOLUTEPATHS | ARCHIVE_EXTRACT_NO_OVERWRITE);
    unsigned long long total = 0, entries = 0;
    int code = 0;
    archive_entry *entry;
    while (code == 0) {
        const int r = archive_read_next_header(a, &entry);
        if (r == ARCHIVE_EOF) break;
        if (r < ARCHIVE_WARN) { std::fprintf(stderr, "%s\n", archive_error_string(a)); code = 1; break; }
        if (archive_entry_is_encrypted(entry)) { code = 4; break; }
        if (++entries > 500000) { code = 3; break; }
        const std::string rel = safeRelative(archive_entry_pathname(entry));
        const mode_t type = archive_entry_filetype(entry);
        if (rel.empty() || (type != AE_IFREG && type != AE_IFDIR && type != AE_IFLNK)) {
            std::fprintf(stderr, "ignoré : %s\n", archive_entry_pathname(entry) ? archive_entry_pathname(entry) : "?");
            continue;
        }
        if (type == AE_IFLNK && !safeLink(rel, archive_entry_symlink(entry))) {
            std::fprintf(stderr, "lien ignoré : %s\n", rel.c_str());
            continue;
        }
        if (const char *hard = archive_entry_hardlink(entry)) {
            const std::string target = safeRelative(hard);
            if (target.empty()) { std::fprintf(stderr, "lien ignoré : %s\n", rel.c_str()); continue; }
            archive_entry_copy_hardlink(entry, target.c_str());
        }
        archive_entry_copy_pathname(entry, rel.c_str());
        archive_entry_set_perm(entry, archive_entry_perm(entry) & 0777 & ~0022);
        if (archive_write_header(disk, entry) < ARCHIVE_WARN) { std::fprintf(stderr, "%s\n", archive_error_string(disk)); code = 1; break; }
        const void *buffer; size_t size; la_int64_t offset;
        for (;;) {
            const int d = archive_read_data_block(a, &buffer, &size, &offset);
            if (d == ARCHIVE_EOF) break;
            if (d < ARCHIVE_WARN) {
                const char *e = archive_error_string(a);
                code = e && (strcasestr(e, "passphrase") || strcasestr(e, "encrypt")) ? 4 : 1;
                std::fprintf(stderr, "%s\n", e ? e : "erreur");
                break;
            }
            total += size;
            if (total > limit) { code = 3; break; }
            if (archive_write_data_block(disk, buffer, size, offset) < ARCHIVE_WARN) { code = 1; break; }
        }
        archive_write_finish_entry(disk);
        if (st.st_size > 0) progress(std::min(1.0, double(archive_filter_bytes(a, -1)) / double(st.st_size)));
    }
    archive_write_free(disk);
    archive_read_free(a);
    if (code == 3) std::fprintf(stderr, "archive démesurée\n");
    return code;
}

static int compress(const char *format, const char *input, const char *output) {
    const fs::path root = fs::path(input).lexically_normal();
    const fs::path parent = root.parent_path();
    unsigned long long total = 0, doneBytes = 0;
    std::error_code ec;
    if (fs::is_directory(root, ec)) {
        for (const auto &e : fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, ec))
            if (e.is_regular_file(ec) && !e.is_symlink(ec)) total += e.file_size(ec);
    } else total = fs::file_size(root, ec);

    archive *w = archive_write_new();
    const std::string f = format;
    if (f == "zip") archive_write_set_format_zip(w);
    else if (f == "7z") archive_write_set_format_7zip(w);
    else {
        archive_write_set_format_pax_restricted(w);
        if (f == "tar.zst") archive_write_add_filter_zstd(w);
        else if (f == "tar.gz") archive_write_add_filter_gzip(w);
        else { archive_write_free(w); return 1; }
    }
    if (archive_write_open_filename(w, output) != ARCHIVE_OK) { std::fprintf(stderr, "%s\n", archive_error_string(w)); archive_write_free(w); return 1; }
    archive *disk = archive_read_disk_new();
    archive_read_disk_set_symlink_physical(disk);  // liens gardés comme liens, jamais suivis
    archive_read_disk_set_standard_lookup(disk);
    if (archive_read_disk_open(disk, root.c_str()) != ARCHIVE_OK) { archive_read_free(disk); archive_write_free(w); return 1; }
    int code = 0;
    std::vector<char> buffer(1 << 16);
    for (;;) {
        archive_entry *entry = archive_entry_new();
        const int r = archive_read_next_header2(disk, entry);
        if (r == ARCHIVE_EOF) { archive_entry_free(entry); break; }
        if (r < ARCHIVE_WARN) { std::fprintf(stderr, "%s\n", archive_error_string(disk)); archive_entry_free(entry); code = 1; break; }
        archive_read_disk_descend(disk);
        const fs::path full = archive_entry_sourcepath(entry);
        archive_entry_copy_pathname(entry, full.lexically_relative(parent).c_str());
        if (archive_write_header(w, entry) < ARCHIVE_WARN) { std::fprintf(stderr, "%s\n", archive_error_string(w)); archive_entry_free(entry); code = 1; break; }
        if (archive_entry_filetype(entry) == AE_IFREG && archive_entry_size(entry) > 0) {
            const int fd = open(full.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
            if (fd < 0) { archive_entry_free(entry); code = 1; break; }
            ssize_t n;
            while ((n = read(fd, buffer.data(), buffer.size())) > 0) {
                if (archive_write_data(w, buffer.data(), size_t(n)) < 0) { code = 1; break; }
                doneBytes += n;
                if (total > 0) progress(std::min(1.0, double(doneBytes) / double(total)));
            }
            close(fd);
        }
        archive_entry_free(entry);
        if (code) break;
    }
    archive_read_free(disk);
    if (archive_write_close(w) != ARCHIVE_OK) code = 1;
    archive_write_free(w);
    return code;
}

// Une carte graphique Vulkan matérielle (llvmpipe et autres rendus logiciels exclus).
static int vulkan() {
    void *lib = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!lib) { std::puts("absent"); return 5; }
    auto getProc = reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(lib, "vkGetInstanceProcAddr"));
    auto create = reinterpret_cast<PFN_vkCreateInstance>(getProc(nullptr, "vkCreateInstance"));
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO, nullptr, "sora-karakuri", 1, nullptr, 0, VK_API_VERSION_1_1};
    VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, nullptr, 0, &app, 0, nullptr, 0, nullptr};
    VkInstance instance;
    if (!create || create(&info, nullptr, &instance) != VK_SUCCESS) { std::puts("absent"); return 5; }
    auto enumerate = reinterpret_cast<PFN_vkEnumeratePhysicalDevices>(getProc(instance, "vkEnumeratePhysicalDevices"));
    auto properties = reinterpret_cast<PFN_vkGetPhysicalDeviceProperties>(getProc(instance, "vkGetPhysicalDeviceProperties"));
    auto destroy = reinterpret_cast<PFN_vkDestroyInstance>(getProc(instance, "vkDestroyInstance"));
    uint32_t count = 0;
    enumerate(instance, &count, nullptr);
    std::vector<VkPhysicalDevice> devices(count);
    enumerate(instance, &count, devices.data());
    int code = 5;
    for (auto d : devices) {
        VkPhysicalDeviceProperties p;
        properties(d, &p);
        if (p.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) continue;
        std::printf("%s\n", p.deviceName);
        code = 0;
        break;
    }
    if (code) std::puts("logiciel");
    destroy(instance, nullptr);
    return code;
}

int main(int argc, char **argv) {
    const std::string command = argc > 1 ? argv[1] : "";
    if (command == "extract" && argc == 4) return extract(argv[2], argv[3]);
    if (command == "compress" && argc == 5) return compress(argv[2], argv[3], argv[4]);
    if (command == "vulkan") return vulkan();
    std::fprintf(stderr, "usage : sora-karakuri-task extract|compress|vulkan …\n");
    return 1;
}
