<?php
// This file is part of the openmediavault-scst plugin (not part of core OpenMediaVault).
// License: GPL-3.0-or-later

namespace OMV\System\Storage\Backend;

trait ScstHiddenTrait
{
    private function buildDeviceTree(array $seedPaths): array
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
            $cached = $this->buildDeviceTree($this->getScstSeeds());
        }
        if (!is_string($deviceFile) || $deviceFile === "" || !str_starts_with($deviceFile, "/dev/")) {
            return false;
        }
        $real = realpath($deviceFile);
        return ($real !== false) && in_array($real, $cached, true);
    }
}

