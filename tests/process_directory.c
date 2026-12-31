#include <assert.h>
#include <ziran_process.h>

int main(int argc, char **argv) {
  assert(argc == 7);
  const char *root = argv[1], *tree = argv[2], *child = argv[3];
  const char *file = argv[4], *link = argv[5], *cleanup = argv[6];
  struct stat info;
  assert(ziran_process_stat(NULL, &info, 1) == -1 && errno == EINVAL);
  assert(ziran_process_stat(root, NULL, 1) == -1 && errno == EINVAL);
  assert(stat(root, &info) == -1 && errno == ENOENT);
  assert(ziran_process_stat(root, &info, 1) == 0 && S_ISDIR(info.st_mode));
  assert(ziran_process_stat(tree, &info, 1) == -1 && errno == ENOENT);
  assert(S_ISDIR(info.st_mode));
  assert(ziran_process_mkdir(tree, 0700) == 0);
  assert(ziran_process_mkdir(tree, 0700) == -1 && errno == EEXIST);
  assert(ziran_process_mkdir(child, 0700) == 0);
  assert(ziran_process_stat(child, &info, 0) == 0 && S_ISDIR(info.st_mode));
  assert((info.st_mode & 0777) == 0700);
  assert(stat(child, &info) == -1 && errno == ENOENT);
  assert(ziran_process_rmdir(tree) == -1 && errno == ENOTEMPTY);
  assert(ziran_process_unlink(child) == -1 && errno == EISDIR);
  assert(ziran_process_rmdir(child) == 0);
  assert(ziran_process_stat(link, &info, 0) == 0 && S_ISLNK(info.st_mode));
  assert(ziran_process_stat(link, &info, 1) == 0 && S_ISREG(info.st_mode));
  assert(info.st_size == 3 && info.st_mtim.tv_sec == 1700000000 &&
         info.st_mtim.tv_nsec == 123456789);
  assert(ziran_process_rmdir(file) == -1 && errno == ENOTDIR);
  assert(ziran_process_unlink(link) == 0);
  assert(ziran_process_stat(file, &info, 1) == 0);
  assert(ziran_process_remove_all(cleanup) == 0);
  assert(ziran_process_remove_all(cleanup) == 0);
  assert(ziran_process_rmdir(tree) == 0);
  return 0;
}
