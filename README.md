# build
```
curl -OL https://raw.githubusercontent.com/mojyack/submod/refs/heads/main/submod
chmod u+x ./submod
./submod clone
meson setup build
ninja -C build
```

# run
```
# run as root
./probe-sysfw.sh
build/cli
./probe-sysfw.sh -u
```
