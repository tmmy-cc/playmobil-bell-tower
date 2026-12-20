//
// Created by thomasstahl on 20.12.26.
//

// Renders the settings page on the host, to look at in a browser: render_page <file.html> [portal]

#include <cstdio>
#include <string>

#include "page.h"

int main(int argc, char** argv) {
    bool const        portal = argc > 2 && std::string(argv[2]) == "portal";
    std::string const page =
        bell_tower::test::render_page(bell_tower::test::sample_config(),
                                      portal ? bell_tower::web::Mode::SetupPortal : bell_tower::web::Mode::Station);
    char const* const path = argc > 1 ? argv[1] : "page.html";
    FILE*             out  = std::fopen(path, "w");
    if(out == nullptr) {
        std::perror(path);
        return 1;
    }
    std::fwrite(page.data(), 1, page.size(), out);
    std::fclose(out);
    std::printf("%zu bytes to %s\n", page.size(), path);
    return page.empty() ? 1 : 0;
}
