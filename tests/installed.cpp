#include <ncmdump>

int main(int argc, char** argv) {
    if (argc != 2)
        return 1;
    auto* track = CreateNeteaseCrypt(argv[1]);
    if (!track)
        return 2;
    DestroyNeteaseCrypt(track);
    return 0;
}
