#include "viewer.h"

int main() {
    Viewer viewer;
    if (!viewer.init(1280, 720)) return -1;
    viewer.run();
    return 0;
}
