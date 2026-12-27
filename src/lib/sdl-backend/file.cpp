#include <lib/diagnostic_logging.h>
#include <lib/webperformance.h>
#include <lib/file.h>
#include <lib/custom_event_files.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#ifdef __EMSCRIPTEN__
# include <emscripten.h>
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_room_track_projection(int profile, int index)
{
    const int projection = profile >= 0 && profile <= 7 && index >= 0 && index < 55 ? profile * 256 + index : -1;
    custom_event::roomTrackProjection.store(projection, std::memory_order_release);
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_track_art_ready(unsigned index, unsigned flags)
{
    if (index < custom_event::stagedArtwork.size())
        custom_event::stagedArtwork[index].store(flags & 3, std::memory_order_release);
}
#endif
#ifdef _WIN32
# include <windows.h>
# include <io.h>
#else
# include <unistd.h>
# include <dirent.h>
# include <fnmatch.h>
# define _open   open
# define _close  close
# define _dup    dup
# define _lseek  lseek
# define _read   read
# define _write  write
# define _unlink unlink
# define _chsize ftruncate
# define O_BINARY 0
#endif
#include <algorithm>
#include <cerrno>
#include <SDL3/SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten/threading.h>
#endif


namespace win32
{

static void notifyUserFile(const std::string& path, bool failed, bool removed = false)
{
#ifdef __EMSCRIPTEN__
    // Filesystem calls already proxy to the browser main thread. Copy the
    // closed file there before this worker can reopen it; IndexedDB is async.
    MAIN_THREAD_EM_ASM({
        const storage = Module['nfsUserStorage'];
        if (storage) {
            const path = UTF8ToString($0);
            if ($1) storage.fileError(path); else storage.fileClosed(path, !!$2);
        }
    }, path.c_str(), failed, removed);
#else
    NFS2_USE(path); NFS2_USE(failed); NFS2_USE(removed);
#endif
}

static std::string s_currentDirectory = "c:\\nfs2se\\";
static std::string s_dataDirectory = "./";
static std::string s_cdDirectory = "./";

static std::string moveToRoot(const std::string& path)
{
    if (path.size() >= 2 && path[1] == ':')
    {
        /* Absolute Win32 path (e.g. D:\DATA\...) - map to CD directory */
        if (path.size() >= 3 && path[2] == '\\')
            return s_cdDirectory + std::string(path.begin() + 3, path.end());
        else
            return s_cdDirectory + std::string(path.begin() + 2, path.end());
    }
#ifndef _WIN32
    else if (path == "nul")
    {
        return "/dev/null";
    }
#endif
    else
    {
        /* Relative path - map to local install directory */
        return s_dataDirectory + path;
    }
}

static std::string resolvePathCaseInsensitive(const std::string& path)
{
    if (path.empty())
        return path;

    std::string resolved;
    std::string::size_type start = 0;

    if (path[0] == '/')
    {
        resolved = "/";
        start = 1;
    }
    else if (path.size() >= 2 && path[0] == '.' && path[1] == '/')
    {
        resolved = "./";
        start = 2;
    }

    while (start < path.size())
    {
        std::string::size_type end = path.find('/', start);
        if (end == std::string::npos)
            end = path.size();

        std::string component(path, start, end - start);
        if (component.empty() || component == ".")
        {
            start = end + 1;
            continue;
        }

        /* Try exact match first */
        std::string candidate = resolved + component;
        struct stat st;
        if (stat(candidate.c_str(), &st) == 0)
        {
            resolved = candidate;
        }
        else
        {
#ifdef _WIN32
            /* Windows filesystems are case-insensitive; just append the
             * component as-is and let the OS handle it. */
            resolved += component;
#else
            /* Scan directory for a case-insensitive match */
            const char* dirToOpen = resolved.empty() ? "." : resolved.c_str();
            DIR* dir = opendir(dirToOpen);
            bool found = false;
            if (dir)
            {
                struct dirent* entry;
                while ((entry = readdir(dir)) != nullptr)
                {
                    if (strcasecmp(entry->d_name, component.c_str()) == 0)
                    {
                        resolved += entry->d_name;
                        found = true;
                        break;
                    }
                }
                closedir(dir);
            }
            if (!found)
            {
                /* No match found, keep original (e.g. file to be created) */
                resolved += component;
            }
#endif
        }

        if (end < path.size())
            resolved += '/';

        start = end + 1;
    }

    return resolved;
}

static std::string resolveGamePath(const char* filename)
{
    std::string path = moveToRoot(filename);
    std::transform(path.begin(), path.end(), path.begin(), ::tolower);
    std::replace(path.begin(), path.end(), '\\', '/');
    path = resolvePathCaseInsensitive(path);
    constexpr std::string_view customArtwork = "/fedata/art/track/custom";
    if (const auto marker = path.rfind(customArtwork); marker != std::string::npos) {
        const auto name = path.substr(marker + customArtwork.size());
        if (name.size() == 6 && name.compare(2, 4, ".viv") == 0 &&
            name[0] >= '0' && name[0] <= '5' && name[1] >= '0' && name[1] <= '9') {
            const unsigned index = 10 * (name[0] - '0') + name[1] - '0';
            if (index < 55) return "/nfs3-custom-tracks/" + std::to_string(index) + "/selection.viv";
        }
    }
    int projection = custom_event::activeTrackProjection.load(std::memory_order_acquire);
    if (projection < 0)
        projection = custom_event::roomTrackProjection.load(std::memory_order_acquire);
    if (projection >= 0) {
        std::string directory = "/gamedata/tracks/trk000/";
        directory[directory.size() - 2] += projection >> 8;
        const std::string stage = "/nfs3-custom-tracks/" + std::to_string(projection & 255) + '/';
        if (const auto marker = path.find(directory); marker != std::string::npos)
            return stage + path.substr(marker + directory.size());
        if ((custom_event::stagedArtwork[projection & 255].load(std::memory_order_acquire) & custom_event::loadingArt) &&
            path.find("/fedata/art/slides/") != std::string::npos) {
            const auto name = path.substr(path.find_last_of('/') + 1);
            const bool carSlide = name.size() == 9 && name.compare(2, 7, "_00.qfs") == 0 &&
                name[0] >= '0' && name[0] <= '9' && name[1] >= '0' && name[1] <= '9';
            if (carSlide || (name.size() > 10 && name.rfind("addon-", 0) == 0 &&
                name.compare(name.size() - 4, 4, ".qfs") == 0)) return stage + "loading.qfs";
        }
    }
    const bool localEvent = custom_event::isolatedResults.load(std::memory_order_acquire);
    if (localEvent || custom_event::isolatedRoomResults.load(std::memory_order_acquire)) {
        const auto start = path.find("/fedata/");
        if (start != std::string::npos) {
            const auto relative = path.substr(start);
            if ((localEvent && relative == "/fedata/config/config.dat") ||
                relative.rfind("/fedata/stats/", 0) == 0 ||
                relative.rfind("/fedata/save/", 0) == 0)
                return "/nfs3-custom-profile" + relative;
        }
    }
    return path;
}

std::string File::resolvePath(const char* filename)
{
    return resolveGamePath(filename);
}

x86::reg32 File::getAttributes(const char* filename, x86::reg32& error)
{
    error = 0;
    if (!filename || !*filename)
    {
        error = filename ? 3 : 87; // PATH_NOT_FOUND / INVALID_PARAMETER
        return INVALID_FILE_ATTRIBUTES;
    }
    std::string path = resolveGamePath(filename);
#ifdef _WIN32
    auto attributes = ::GetFileAttributesA(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) error = ::GetLastError();
    return attributes;
#else
    struct stat data;
    if (stat(path.c_str(), &data) == 0)
    {
        if (S_ISDIR(data.st_mode)) return FILE_ATTRIBUTE_DIRECTORY;
        return (data.st_mode & (S_IWUSR | S_IWGRP | S_IWOTH))
            ? FILE_ATTRIBUTE_NORMAL : FILE_ATTRIBUTE_READONLY;
    }
    const int failure = errno;
    switch (failure)
    {
    case ENOENT:
    {
        while (path.size() > 1 && path.back() == '/') path.pop_back();
        auto slash = path.rfind('/');
        std::string parent = slash == std::string::npos ? "." : slash == 0 ? "/" : path.substr(0, slash);
        error = stat(parent.c_str(), &data) == 0 && S_ISDIR(data.st_mode) ? 2 : 3;
        break;
    }
    case ENOTDIR: error = 3; break;
    case EACCES: case EPERM: error = 5; break;
    case ENAMETOOLONG: error = 206; break;
    default: error = 31; break; // GEN_FAILURE, never fabricated attributes.
    }
    return INVALID_FILE_ATTRIBUTES;
#endif
}

FileEnumerator::FileEnumerator(const char* filename)
    :   m_pattern(moveToRoot(filename))
    ,   m_index(-1)
{
    if (custom_event::isolatedResults.load(std::memory_order_acquire))
        m_pattern = resolveGamePath(filename);
    std::transform(m_pattern.begin(), m_pattern.end(), m_pattern.begin(), ::tolower);
    SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "Enumerate %s", m_pattern.c_str());
#ifdef _WIN32
    NFS2_ASSERT(sizeof(::WIN32_FIND_DATAA) == sizeof(WIN32_FIND_DATAA));
    ::WIN32_FIND_DATAA findData;
    WIN32_FIND_DATAA result;
    ::HANDLE h = ::FindFirstFileA(m_pattern.c_str(), &findData);
    if (h != ::HANDLE(-1))
    {
        memcpy(&result, &findData, sizeof(result));
        SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "  ->  %s", result.cFileName);
        m_files.push_back(result);
    }
    while (::FindNextFileA(h, &findData))
    {
        memcpy(&result, &findData, sizeof(result));
        SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "  ->  %s", result.cFileName);
        m_files.push_back(result);
    }
    ::FindClose(h);
#else
    for (std::string::iterator it = m_pattern.begin(); it != m_pattern.end(); ++it)
        if (*it == '\\') *it = '/';
    /* hack - replace *.* with *
     * I hate windows
     */
    size_t pos = m_pattern.find("*.*");
    if (pos != std::string::npos)
        m_pattern.replace(pos, 3, "*");
    /* Case-insensitive file enumeration for Win32 compatibility */
    std::string dirPath, filePattern;
    size_t lastSlash = m_pattern.rfind('/');
    if (lastSlash != std::string::npos)
    {
        dirPath = m_pattern.substr(0, lastSlash);
        filePattern = m_pattern.substr(lastSlash + 1);
    }
    else
    {
        dirPath = ".";
        filePattern = m_pattern;
    }
    dirPath = resolvePathCaseInsensitive(dirPath);
#if defined(__EMSCRIPTEN__) && defined(NFS_WEB_DIAGNOSTICS)
    std::fprintf(stderr, "[files] FindFirstFile guest=\"%s\" mapped=\"%s\" directory=\"%s\" mask=\"%s\"\n",
                 filename, m_pattern.c_str(), dirPath.c_str(), filePattern.c_str());
#endif
    DIR* d = opendir(dirPath.c_str());
    if (d)
    {
        struct dirent* entry;
        while ((entry = readdir(d)) != nullptr)
        {
            if (fnmatch(filePattern.c_str(), entry->d_name, FNM_CASEFOLD) == 0)
            {
                std::string fullPath = dirPath + "/" + entry->d_name;
                struct stat buffer;
                stat(fullPath.c_str(), &buffer);
                WIN32_FIND_DATAA data;
                memset(&data, 0, sizeof(data));
                data.dwFileAttributes = (buffer.st_mode & S_IFDIR) ? 16 : 0;
                data.nFileSizeHigh = 0;
                data.nFileSizeLow = buffer.st_size;
                strncpy(data.cFileName, entry->d_name, sizeof(data.cFileName)-1);
                m_files.push_back(data);
            }
        }
        closedir(d);
    }
#if defined(__EMSCRIPTEN__) && defined(NFS_WEB_DIAGNOSTICS)
    std::fprintf(stderr, "[files] FindFirstFile matches=%zu\n", m_files.size());
#endif
#endif
}

FileEnumerator::~FileEnumerator()
{
}

bool FileEnumerator::findNext(WIN32_FIND_DATAA *data)
{
    m_index++;
    if (size_t(m_index) >= m_files.size())
    {
        return false;
    }
    else
    {
        memcpy(data, &m_files[m_index], sizeof(*data));
        return true;
    }
}

File::File(int file, const char* name)
    :   m_file(_dup(file))
    ,   m_filename(name)
{
}

File::File(const File& other)
    :   m_file(_open(other.m_filename.c_str(), O_RDONLY|O_BINARY, 0664))
    ,   m_filename(other.m_filename)
{
    NFS_DIAGNOSTIC(SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "opening file %s for Map", m_filename.c_str()));
}

File::File(const char* path, x86::reg32 mode, x86::reg32 flags, x86::reg32 creationFlags)
    :   m_file()
    ,   m_filename(resolveGamePath(path))
{
    NFS2_USE(flags);
    //NFS2_ASSERT((flags & FILE_FLAG_OVERLAPPED) == 0);
    int openFlags = O_BINARY;
    switch(mode)
    {
    case GENERIC_READ:
        openFlags |= O_RDONLY;
        break;
    case GENERIC_WRITE:
        openFlags |= O_WRONLY;
        break;
    case GENERIC_READ|GENERIC_WRITE:
        openFlags |= O_RDWR;
        break;
    default:
        NFS2_ASSERT(false);
    }
    switch(creationFlags)
    {
    case CREATE_NEW:
        openFlags |= O_CREAT;
        break;
    case CREATE_ALWAYS:
        openFlags |= O_CREAT | O_TRUNC;
        break;
    case OPEN_ALWAYS:
        openFlags |= O_CREAT;
        break;
    case OPEN_EXISTING:
        break;
    case TRUNCATE_EXISTING:
        openFlags |= O_TRUNC;
        break;
    default:
        NFS2_ASSERT(false);
    }

    m_file = _open(m_filename.c_str(), openFlags, 0664);
    if (m_file == -1)
    {
        const int openError = errno;
        webperf::add(webperf::FileErrors);
        // EA probes optional files through the same call used for required assets.
        // The guest still receives the original invalid handle on open failure.
        if (NFS_DIAGNOSTICS || openError != ENOENT || (mode & GENERIC_WRITE))
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "unable to open file %s", m_filename.c_str());
        if (mode & GENERIC_WRITE) notifyUserFile(m_filename, true);
    }
    else
    {
        NFS_DIAGNOSTIC(SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "opening file %s", m_filename.c_str()));
        m_changed = (mode & GENERIC_WRITE) && (openFlags & O_TRUNC);
    }
}

File::~File()
{
    if (m_file != -1)
    {
        const bool closed = _close(m_file) == 0;
        NFS_DIAGNOSTIC(SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "closing file %s", m_filename.c_str()));
        if (m_changed || m_writeFailed)
            notifyUserFile(m_filename, m_writeFailed || !closed);
    }
}

x86::reg32 File::seek(x86::reg32 mode, x86::sreg32 offset)
{
    int seekMode = 0;
    switch(mode)
    {
    case 0:
        seekMode = SEEK_SET;
        break;
    case 1:
        seekMode = SEEK_CUR;
        break;
    case 2:
        seekMode = SEEK_END;
        break;
    default:
        NFS2_ASSERT(false);
        break;
    }
    x86::reg32 result = _lseek(m_file, offset, seekMode);
    return result;
}

x86::reg32 File::read(void* buffer, x86::reg32 max, x86::reg32* totalRead)
{
    webperf::Scope measured(webperf::FileRead);
    *totalRead = ::_read(m_file, buffer, max);
    if (*totalRead != x86::reg32(-1)) webperf::add(webperf::ReadBytes, *totalRead);
    return *totalRead != x86::reg32(-1); //*totalRead == max;
}

x86::reg32 File::write(const void* buffer, x86::reg32 max, x86::reg32* totalWritten)
{
    *totalWritten = ::_write(m_file, buffer, max);
    if (*totalWritten != x86::reg32(-1) && *totalWritten) m_changed = true;
    if (*totalWritten != max) m_writeFailed = true;
    return *totalWritten == max;
}

x86::reg32 File::truncate()
{
    SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "Truncating file %s", m_filename.c_str());
    const bool result = _chsize(m_file, _lseek(m_file, 0, 1)) == 0;
    if (result) m_changed = true; else m_writeFailed = true;
    return result;
}

x86::reg32 File::size() const
{
    struct stat buffer;
    fstat(m_file, &buffer);
    return buffer.st_size;
}

const std::string& File::getCurrentDirectory()
{
    return s_currentDirectory;
}

void File::setCurrentDirectory(const char* path)
{
    s_currentDirectory = path;
    if (s_currentDirectory.back() != '\\')
        s_currentDirectory.append("\\");
}

void File::setDataDirectory(const char* path)
{
    s_dataDirectory = path;
    if (s_dataDirectory.back() != '/')
        s_dataDirectory.append("/");
}

void File::setCdDirectory(const char* path)
{
    s_cdDirectory = path;
    if (s_cdDirectory.back() != '/')
        s_cdDirectory.append("/");
}

x86::reg32 File::remove(const char *filename)
{
    const auto f = resolveGamePath(filename);
    if (_unlink(f.c_str()) != 0)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "unable to delete file %s", filename);
        return 0;
    }
    else
    {
        SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "Deleting file %s", filename);
        notifyUserFile(f, false, true);
        return 1;
    }
}

}

