// Where the tests' local files are (build\ is never tracked: the guns' shapes, the meshes' dumps, the recordings), without a word on whose PC it is: this checkout's own build folder, or the
// main checkout's from a worktree beside its settings (three folders up), whether the test is run from the checkout's folder or from build\.
#pragma once

#include <fstream>
#include <string>

namespace buildfolder {

inline constexpr const char* kPlaces[] = {"build", "..\\build", "..\\..\\..\\build", "..\\..\\..\\..\\build"};
// The first of them that has that file ("guns\\m416.bin"); with none "build", as the lines that say what's missing name it.
inline std::string With(const char* file) {
    for (const char* place : kPlaces)
        if (std::ifstream(std::string(place) + "\\" + file, std::ios::binary))
            return place;
    return kPlaces[0];
}

}  // namespace buildfolder
