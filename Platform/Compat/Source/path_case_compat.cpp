#include "path_case_compat.h"
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>
#include <mutex>
#include <unordered_map>

static bool PathExists(const std::string &p)
{
	struct stat st;
	return stat(p.c_str(), &st) == 0;
}

static std::mutex s_caseMutex;
static std::unordered_map<std::string, std::string> s_caseCache;

std::string G64_ResolvePath(const char *path)
{
	if (!path) return std::string();
	std::string norm(path);
	for (char &c : norm)
		if (c == '\\') c = '/';
	if (norm.empty() || PathExists(norm)) return norm;

	{
		std::lock_guard<std::mutex> lock(s_caseMutex);
		auto it = s_caseCache.find(norm);
		if (it != s_caseCache.end()) return it->second;
	}

	// Walk component by component.
	std::string cur = norm[0] == '/' ? "/" : "";
	size_t pos = norm[0] == '/' ? 1 : 0;
	bool ok = true;
	while (pos <= norm.size())
	{
		size_t next = norm.find('/', pos);
		if (next == std::string::npos) next = norm.size();
		std::string comp = norm.substr(pos, next - pos);
		pos = next + 1;
		if (comp.empty() || comp == ".") continue;
		std::string candidate = cur.empty() ? comp : (cur.back() == '/' ? cur + comp : cur + "/" + comp);
		if (comp != ".." && !PathExists(candidate))
		{
			bool found = false;
			DIR *d = opendir(cur.empty() ? "." : cur.c_str());
			if (d)
			{
				while (dirent *e = readdir(d))
				{
					if (strcasecmp(e->d_name, comp.c_str()) == 0)
					{
						candidate = cur.empty() ? e->d_name : (cur.back() == '/' ? cur + e->d_name : cur + "/" + e->d_name);
						found = true;
						break;
					}
				}
				closedir(d);
			}
			if (!found) { ok = false; break; }
		}
		cur = candidate;
	}
	std::string result = ok ? cur : norm;
	{
		std::lock_guard<std::mutex> lock(s_caseMutex);
		if (s_caseCache.size() > 65536) s_caseCache.clear();
		s_caseCache.emplace(norm, result);
	}
	return result;
}
