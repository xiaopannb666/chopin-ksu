### AnyKernel3 Ramdisk Mod Script
## osm0sis @ xda-developers
## chopin (Redmi Note 10 Pro 5G / POCO X3 GT, MT6893) 定制版

### AnyKernel setup
properties() { '
kernel.string=chopin 4.14.186 + SukiSU-Nova
do.devicecheck=1
do.modules=0
do.systemless=1
do.cleanup=1
do.cleanuponabort=0
device.name1=chopin
device.name2=M2104K10AC
device.name3=Redmi Note 10 Pro 5G
device.name4=POCO X3 GT
device.name5=
supported.versions=
supported.patchlevels=
supported.vendorpatchlevels=
'; } # end properties


### AnyKernel install
## boot files attributes
boot_attributes() {
set_perm_recursive 0 0 755 644 $RAMDISK/*;
set_perm_recursive 0 0 750 750 $RAMDISK/init* $RAMDISK/sbin;
} # end attributes

# boot shell variables
BLOCK=boot;
IS_SLOT_DEVICE=1;
RAMDISK_COMPRESSION=auto;
PATCH_VBMETA_FLAG=auto;

# import functions/variables and setup patching - see for reference (DO NOT REMOVE)
. tools/ak3-core.sh;

# boot install
# split_boot: 只替换 kernel(Image)，不动 ramdisk。
# 非 GKI KernelSU 不需要改 ramdisk，ksud 由 manager 首次启动时部署到 /data/adb/ksu
split_boot;

flash_boot;
## end boot install