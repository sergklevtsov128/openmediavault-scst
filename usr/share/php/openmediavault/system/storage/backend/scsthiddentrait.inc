<?php

namespace OMV\System\Storage\Backend;

trait ScstHiddenTrait
{
    private function buildDeviceTree(array $seedPaths, bool $includeAllRaidLvm = false): array
    {
        $result = [];
        $visited = [];

        $resolve = function (string $path) use (&$resolve, &$result, &$visited): void {
            if ($path === "" || !str_starts_with($path, "/dev/")) {
                return;
            }
            $real = realpath($path);
            if ($real === false || !str_starts_with($real, "/dev/") || !file_exists($real)) {
                return;
            }
            $name = basename($real);
            if (isset($visited[$name])) {
                return;
            }
            $visited[$name] = true;
            $result[$real] = true;

            $sysBlock = "/sys/class/block/" . $name;
            if (!is_dir($sysBlock)) {
                return;
            }

            // Resolve all logical volumes belonging to the same LVM Volume Group
            if (str_starts_with($name, "dm-") && is_file($sysBlock . "/dm/name")) {
                $dmName = trim((string)@file_get_contents($sysBlock . "/dm/name"));
                $parts = preg_split("/(?<!-)-(?!-)/", $dmName, 2);
                $vgName = isset($parts[0]) ? str_replace("--", "-", $parts[0]) : "";
                if ($vgName !== "") {
                    foreach (glob("/sys/class/block/dm-*/dm/name") ?: [] as $otherDm) {
                        $otherName = trim((string)@file_get_contents($otherDm));
                        if (str_starts_with($otherName, str_replace("-", "--", $vgName) . "-")) {
                            $resolve("/dev/" . basename(dirname(dirname($otherDm))));
                        }
                    }
                }
            }

            // Traverse down through underlying slave devices (LV -> PV -> RAID -> physical disk)
            foreach (glob($sysBlock . "/slaves/*") ?: [] as $slave) {
                $resolve("/dev/" . basename($slave));
            }

            // Traverse up to parent block device if this is a partition
            if (is_file($sysBlock . "/partition")) {
                $realSys = realpath($sysBlock);
                if ($realSys !== false) {
                    $parentName = basename(dirname($realSys));
                    if ($parentName !== "" && $parentName !== "block" && file_exists("/dev/" . $parentName)) {
                        $resolve("/dev/" . $parentName);
                    }
                }
            }

            // Include all sibling partitions of the block device
            $realSysSelf = realpath($sysBlock);
            if ($realSysSelf !== false && is_dir($realSysSelf)) {
                foreach (glob($realSysSelf . "/" . $name . "*") ?: [] as $partDir) {
                    if (is_file($partDir . "/partition")) {
                        $resolve("/dev/" . basename($partDir));
                    }
                }
            }
        };

        foreach ($seedPaths as $p) {
            $resolve($p);
        }

        // Include all RAID arrays and LVM devices to protect underlying disks from wiping
        if ($includeAllRaidLvm) {
            foreach (glob("/sys/class/block/md*") ?: [] as $mdDir) {
                $resolve("/dev/" . basename($mdDir));
            }
            foreach (glob("/sys/class/block/dm-*") ?: [] as $dmDir) {
                $resolve("/dev/" . basename($dmDir));
            }
            $pvsOut = [];
            @exec("pvs --noheadings -o pv_name 2>/dev/null", $pvsOut);
            foreach ($pvsOut as $pv) {
                $pv = trim($pv);
                if ($pv !== "") {
                    $resolve($pv);
                }
            }
        }

        return array_keys($result);
    }

    private function getScstSeeds(): array
    {
        $seeds = [];
        foreach (glob("/sys/kernel/scst_tgt/devices/*/filename") ?: [] as $file) {
            $lines = @file($file, FILE_IGNORE_NEW_LINES | FILE_SKIP_EMPTY_LINES);
            $dev = trim((string)($lines[0] ?? ""));
            if (str_starts_with($dev, "/dev/")) {
                $seeds[] = $dev;
            }
        }
        return $seeds;
    }

    // Devices hidden from File Systems and Multiple Device dropdowns (SCST-backed only)
    protected function isScstHiddenDevice($deviceFile): bool
    {
        static $cached = null;
        if ($cached === null) {
            $cached = $this->buildDeviceTree($this->getScstSeeds(), false);
        }
        if (!is_string($deviceFile) || $deviceFile === "" || !str_starts_with($deviceFile, "/dev/")) {
            return false;
        }
        $real = realpath($deviceFile);
        return ($real !== false) && in_array($real, $cached, true);
    }

    // Physical disks protected from wiping in Storage -> Disks (SCST + all RAID/LVM members)
    protected function isWipeProtectedDisk($deviceFile): bool
    {
        static $cachedProtected = null;
        if ($cachedProtected === null) {
            $cachedProtected = $this->buildDeviceTree($this->getScstSeeds(), true);
        }
        if (!is_string($deviceFile) || $deviceFile === "" || !str_starts_with($deviceFile, "/dev/")) {
            return false;
        }
        $real = realpath($deviceFile);
        return ($real !== false) && in_array($real, $cachedProtected, true);
    }
}
