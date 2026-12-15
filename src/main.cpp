#include "renderer.hpp"

// Usage: pcviewer [path/to/cloud.las|.ply]
int main(int argc, char** argv) {
  render_test(argc > 1 ? argv[1] : "");
  return 0;
}
