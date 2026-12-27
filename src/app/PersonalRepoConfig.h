#pragma once

#include <cwchar>
#include <string>

namespace personal_repo {

// Configura aqui tu usuario y repositorio personal de GitHub.
// Ejemplo: si tu repo es https://github.com/miusuario/MacDock-v2
//   kGithubOwner = L"miusuario";
//   kGithubRepo  = L"MacDock-v2";
inline constexpr wchar_t kGithubOwner[] = L"iFrancoPantoja";
inline constexpr wchar_t kGithubRepo[] = L"MacDock-v2";

inline bool IsConfigured() {
    return wcscmp(kGithubOwner, L"TU_USUARIO_GITHUB") != 0 &&
           kGithubOwner[0] != L'\0' &&
           kGithubRepo[0] != L'\0';
}

inline std::wstring RepoSlug() {
    return std::wstring(kGithubOwner) + L"/" + kGithubRepo;
}

inline std::wstring RepoSlugLower() {
    std::wstring s = RepoSlug();
    for (wchar_t& ch : s) {
        if (ch >= L'A' && ch <= L'Z') {
            ch = static_cast<wchar_t>(ch - L'A' + L'a');
        }
    }
    return s;
}

inline std::wstring ReleasesPageUrl() {
    return L"https://github.com/" + RepoSlug() + L"/releases";
}

inline std::wstring IssuesPageUrl() {
    return L"https://github.com/" + RepoSlug() + L"/issues";
}

inline std::wstring LatestReleaseApiPath() {
    return L"/repos/" + RepoSlug() + L"/releases/latest";
}

inline std::wstring AllowedDownloadPathPrefix() {
    return L"/" + RepoSlugLower() + L"/releases/download/";
}

inline std::wstring AllowedRawPathPrefix() {
    return L"/" + RepoSlugLower() + L"/";
}

inline std::wstring SourceDisplayLabel() {
    if (IsConfigured()) {
        return L"GitHub personal: github.com/" + RepoSlug();
    }
    return L"Repositorio personal pendiente (configura src/app/PersonalRepoConfig.h)";
}

}  // namespace personal_repo
