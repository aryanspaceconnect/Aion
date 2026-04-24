#pragma once
#include <string>
#include <fstream>
#include <filesystem>
#include <vector>
#include <iostream>

namespace Alethea {

class DocumentStore {
    std::filesystem::path root_dir;

public:
    DocumentStore(const std::string& path) : root_dir(path) {
        std::filesystem::create_directories(root_dir);
    }

    void save_document(const std::string& url, const std::string& content) {
        // Simple hashing for filename
        std::hash<std::string> hasher;
        std::string filename = std::to_string(hasher(url)) + ".html";
        std::filesystem::path file_path = root_dir / filename;

        std::ofstream out(file_path);
        out << "<!-- " << url << " -->\n";
        out << content;
        out.close();
    }
};

}
