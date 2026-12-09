// Throwaway spike: how fast is getattrlistbulk on this machine's boot volume?
// Counts files/dirs, sums allocated bytes, dedupes by (dev,fileid) to survive firmlinks.
// Does not follow symlinks, does not cross devices.
#define _DARWIN_C_SOURCE
#include <sys/attr.h>
#include <sys/vnode.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <stdint.h>

typedef struct { uint64_t dev; uint64_t id; } ikey_t;
static ikey_t *seen; static size_t seen_cap, seen_len;

static int seen_add(uint64_t dev, uint64_t id){
  if(seen_len*2 >= seen_cap){
    size_t nc = seen_cap? seen_cap*2 : 1<<20;
    ikey_t *n = realloc(seen, nc*sizeof(ikey_t));
    if(!n) return 1;
    seen = n; seen_cap = nc;
  }
  size_t i = ((dev*1099511628211ULL) ^ (id*1469598103934665603ULL)) & (seen_cap-1);
  while(seen[i].dev || seen[i].id){
    if(seen[i].dev==dev && seen[i].id==id) return 0;
    i = (i+1) & (seen_cap-1);
  }
  seen[i].dev=dev; seen[i].id=id; seen_len++;
  return 1;
}

static unsigned long long files, dirs, symlinks, other, denied, skipped_mounts;
static dev_t allowed_dev;
static unsigned long long alloc_bytes, logical_bytes;

static void walk(int fd, int depth){
  if(depth > 64) return;
  size_t bufsz = 1<<18;
  void *buf = malloc(bufsz);
  if(!buf) return;
  struct attrlist al; memset(&al,0,sizeof al);
  al.bitmapcount = ATTR_BIT_MAP_COUNT;
  al.commonattr = ATTR_CMN_RETURNED_ATTRS|ATTR_CMN_NAME|ATTR_CMN_OBJTYPE|ATTR_CMN_FILEID|ATTR_CMN_DEVID;
  al.fileattr = ATTR_FILE_ALLOCSIZE|ATTR_FILE_TOTALSIZE;
  for(;;){
    int n = getattrlistbulk(fd, &al, buf, bufsz, 0);
    if(n < 0){ if(errno==EINTR) continue; break; }
    if(n == 0) break;
    char *p = buf;
    for(int i=0;i<n;i++){
      uint32_t len = *(uint32_t*)p;
      char *e = p + len;
      char *q = p + sizeof(uint32_t);
      attribute_set_t ret = *(attribute_set_t*)q; q += sizeof(attribute_set_t);
      char *name = NULL;
      if(ret.commonattr & ATTR_CMN_NAME){
        attrreference_t *r = (attrreference_t*)q;
        name = ((char*)r) + r->attr_dataoffset;
        q += sizeof(attrreference_t);
      }
      fsobj_type_t t = 0;
      uint64_t dev = 0, fid = 0;
      // attributes arrive in ascending bitmap order: NAME(0x1), DEVID(0x2), OBJTYPE(0x8), FILEID(0x2000000)
      if(ret.commonattr & ATTR_CMN_DEVID){ dev = *(uint32_t*)q; q += sizeof(uint32_t); }
      if(ret.commonattr & ATTR_CMN_OBJTYPE){ t = *(fsobj_type_t*)q; q += sizeof(fsobj_type_t); }
      if(ret.commonattr & ATTR_CMN_FILEID){ fid = *(uint64_t*)q; q += sizeof(uint64_t); }
      off_t total = 0, alloc = 0;
      // file attributes also ascending: TOTALSIZE(0x2), ALLOCSIZE(0x8)
      if(ret.fileattr & ATTR_FILE_TOTALSIZE){ total = *(off_t*)q; q += sizeof(off_t); }
      if(ret.fileattr & ATTR_FILE_ALLOCSIZE){ alloc = *(off_t*)q; q += sizeof(off_t); }

      if(t == VDIR){
        dirs++;
        int skip = 0;
        if(name){
          if(depth==0 && (!strcmp(name,"Volumes")||!strcmp(name,"dev")||!strcmp(name,"net")||
                          !strcmp(name,"home")||!strcmp(name,"cores"))) skip = 1;
          if(name[0]=='.' && (!strcmp(name,".Spotlight-V100")||!strcmp(name,".fseventsd")||
                              !strcmp(name,".Trashes")||!strcmp(name,".MobileBackups"))) skip = 1;
        }
        if(!skip && seen_add(dev,fid) && name && strcmp(name,".") && strcmp(name,"..")){
          int cfd = openat(fd, name, O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
          if(cfd < 0){ denied++; }
          else {
            struct stat cs;
            if(fstat(cfd,&cs)==0 && cs.st_dev != allowed_dev){ skipped_mounts++; close(cfd); }
            else { walk(cfd, depth+1); close(cfd); }
          }
        }
      } else if(t == VLNK){ symlinks++; }
      else if(t == VREG){
        files++; alloc_bytes += alloc; logical_bytes += total;
      } else { other++; }
      p = e;
    }
  }
  free(buf);
}

int main(int argc, char **argv){
  const char *root = argc>1? argv[1] : "/";
  struct stat st;
  if(stat(root,&st)!=0){ perror("stat"); return 1; }
  int fd = open(root, O_RDONLY|O_DIRECTORY);
  if(fd<0){ perror("open"); return 1; }
  { struct stat rs; if(fstat(fd,&rs)!=0){ perror("fstat"); return 1; } allowed_dev = rs.st_dev; }
  struct timespec a,b; clock_gettime(CLOCK_MONOTONIC,&a);
  walk(fd,0);
  clock_gettime(CLOCK_MONOTONIC,&b);
  close(fd);
  double secs = (b.tv_sec-a.tv_sec) + (b.tv_nsec-a.tv_nsec)/1e9;
  printf("root=%s\n", root);
  printf("elapsed_s=%.2f\n", secs);
  printf("files=%llu dirs=%llu symlinks=%llu other=%llu denied_dirs=%llu\n", files,dirs,symlinks,other,denied);
  printf("alloc_gib=%.2f logical_gib=%.2f\n", alloc_bytes/1073741824.0, logical_bytes/1073741824.0);
  printf("skipped_other_mounts=%llu\n", skipped_mounts);
  printf("unique_inodes_seen=%zu\n", seen_len);
  printf("files_per_s=%.0f\n", secs>0? (files+dirs)/secs : 0);
  return 0;
}
