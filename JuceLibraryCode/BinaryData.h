/* =========================================================================================

   This is an auto-generated file: Any edits you make may be overwritten!

*/

#pragma once

namespace BinaryData
{
    extern const char*   OrbitronBold_ttf;
    const int            OrbitronBold_ttfSize = 24668;

    extern const char*   OrbitronExtraBold_ttf;
    const int            OrbitronExtraBold_ttfSize = 24696;

    extern const char*   ZenDotsRegular_ttf;
    const int            ZenDotsRegular_ttfSize = 36884;

    extern const char*   KavoonRegular_ttf;
    const int            KavoonRegular_ttfSize = 69216;

    // Number of elements in the namedResourceList and originalFileNames arrays.
    const int namedResourceListSize = 4;

    // Points to the start of a list of resource names.
    extern const char* namedResourceList[];

    // Points to the start of a list of resource filenames.
    extern const char* originalFilenames[];

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding data and its size (or a null pointer if the name isn't found).
    const char* getNamedResource (const char* resourceNameUTF8, int& dataSizeInBytes);

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding original, non-mangled filename (or a null pointer if the name isn't found).
    const char* getNamedResourceOriginalFilename (const char* resourceNameUTF8);
}
