#ifndef VERSION_H
#define VERSION_H
// The one place the version lives: the screen header, the module info and
// the release notes all use it. Bump NYA_MINOR for every build that goes
// to the PSP, NYA_MAJOR for big releases (minor back to 0).
#define NYA_MAJOR 1
#define NYA_MINOR 2
#define NYA_STR_(x) #x
#define NYA_STR(x)  NYA_STR_(x)
// "v1.00": minor always two digits
#define NYA_VERSION "v" NYA_STR(NYA_MAJOR) "." NYA_MINOR_TEXT
#if NYA_MINOR < 10
#define NYA_MINOR_TEXT "0" NYA_STR(NYA_MINOR)
#else
#define NYA_MINOR_TEXT NYA_STR(NYA_MINOR)
#endif
#endif
