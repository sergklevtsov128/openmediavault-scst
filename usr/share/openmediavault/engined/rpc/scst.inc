<?php
/**
 * This file is part of openmediavault-scst.
 *
 * @license   https://gnu.org GPL Version 3
 * @author    Sergey Klevtsov <sergklevtsov128@gmail.com>
 * @copyright Copyright (c) 2026 Sergey Klevtsov
 *
 * openmediavault-scst is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * openmediavault-scst is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with openmediavault-scst. If not, see <https://www.gnu.org/licenses/>.
 */

namespace OMV\Rpc\Service;

use OMV\Rpc\ServiceAbstract;
use OMV\Rpc\Exception as RpcException;

class SCST extends \OMV\Rpc\ServiceAbstract{
	/**
	 * Get the RPC service name.
	 */
	public function getName() {
		return "SCST";
	}

	/**
	 * Initialize the RPC service.
	 */
	public function initialize() {
		$this->registerMethod("getServiceState");
		$this->registerMethod("getSettings");
		$this->registerMethod("setSettings");
		$this->registerMethod("saveConfig");

		$this->registerMethod("getScstDir");	
		$this->registerMethod("getScstVersions");
		$this->registerMethod("downloadScst");						
		$this->registerMethod("installScst");
		$this->registerMethod("getLinkSpeed");
		$this->registerMethod("new_Nun");
		$this->registerMethod("formatBytes");
		$this->registerMethod("getIQN");
		$this->registerMethod("getListIp");
			
		$this->registerMethod("getDriverTgt");		
		$this->registerMethod("listTargets");
		$this->registerMethod("listPortalTgt");
		$this->registerMethod("getTableTargets");		
		$this->registerMethod("addTargets");
		$this->registerMethod("deleteTargets");
		$this->registerMethod("setStateTarget");
		
		$this->registerMethod("delLpart");
		$this->registerMethod("listScstDevice");
		$this->registerMethod("getImageDir");
		$this->registerMethod("createDiskImage");
		$this->registerMethod("delImagefile");
		$this->registerMethod("getDeviceCandidate");
		$this->registerMethod("getTableDevice");		
		$this->registerMethod("getStateDevice");
		$this->registerMethod("setDevice");
		$this->registerMethod("deleteDevice");
		$this->registerMethod("expandDevice");
		
		$this->registerMethod("getTableGroups");
		$this->registerMethod("getStateGroups");
		$this->registerMethod("getListEditGroups");
		$this->registerMethod("setEditGroups");		
		$this->registerMethod("listTgtGroups");
		$this->registerMethod("listIniGroups");		
		$this->registerMethod("listLunsGroups");		
		$this->registerMethod("add_del_TgtGroups");		
		$this->registerMethod("add_del_IniGroups");
		$this->registerMethod("add_del_LunGroups");		

		$this->registerMethod("getDetail");
		$this->registerMethod("formatDetectedSessions");
	}
		 
	public function getServiceState($params, $context) {
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);
		
        try {
            $cmd = new \OMV\System\Process("systemctl", "is-active", "scst.service");
            $cmd->execute($output, $exitCode);

            // systemctl is-active returns exit code 0 and stdout "active" if the service is running.
            if ($exitCode === 0 && isset($output[0]) && trim($output[0]) === "active") {
                return true;
            }
        } catch (\Exception $e) {
            return false;
        }				
	}
	
    public function getSettings($params, $context){
        // Validate the RPC caller context.
        $this->validateMethodContext($context, [
            "role" => OMV_ROLE_ADMINISTRATOR
        ]);		   
        
        $is_active = $this->getServiceState($params, $context);
        return [
            "enabled" => $is_active,
			"install" => $is_active
        ];
    }
		
	public function setSettings($params, $context) {
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

        $is_active = $this->getServiceState($params, $context);
		$enabled = isset($params['enabled']) ? (bool)$params['enabled'] : false;
		$process = '';

        if ($enabled) {
            if (!$is_active) {
				//Enabling SCST service autostart...
				$autostart = 'enable';
				//Starting SCST service...
				$process = 'start';
            }
        } else {
            if ($is_active) {
				//Disabling SCST service autostart...
				$autostart = 'disable';
				//Disabling SCST service autostart...
				$process = 'stop';
            }
        }
		if ($process !== ''){		
			try {
				//Start-Stop SCST service...
				$cmd = new \OMV\System\Process('systemctl', [$process, 'scst.service']);
				$cmd->setRedirect2to1();
				$cmd->execute();

				//Enabling-Disabling SCST service autostart...
				$cmd = new \OMV\System\Process('systemctl', [$autostart, 'scst.service']);
				$cmd->setRedirect2to1();
				$cmd->execute();
			} catch (\Exception $e) {
				throw new \OMV\Exception(
					sprintf("Failed to %s SCST service: %s", $process, $e->getMessage()), 
					$e->getCode()
				);
			}
		}

        $status = $this->getServiceState($params, $context);
		return [
			"enabled" => $status,
			"install" => $status
		];
	}
	
	public function saveConfig($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

		$is_active = $this->getServiceState($params, $context);
		if (!$is_active) {
			throw new \OMV\Exception("SCST service is not running. Cannot save configuration.");
		}

		$cmdArgs = [
			'-write_config',
			'/etc/scst.conf'
		];
		$cmd = new \OMV\System\Process('scstadmin', $cmdArgs);
		$cmd->setRedirect2to1();
		$cmd->execute($output);
	}	

	public function getScstDir($params, $context) {
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

		// Detect the currently installed OMV major version
		$omvVersion = '';
		$omvOut = [];
		@exec('dpkg-query -W -f=\'${Version}\' openmediavault 2>/dev/null', $omvOut, $omvRet);
		if ($omvRet === 0 && !empty($omvOut[0])) {
			$omvVersion = trim($omvOut[0]);
		}
		$isOmv8OrNewer = ($omvVersion !== '' && (int)$omvVersion >= 8);

		// Detect the currently installed SCST version (check loaded module first, fallback to modinfo)
		$installedVersion = '';
		if (is_readable('/sys/module/scst/version')) {
			$installedVersion = trim((string)@file_get_contents('/sys/module/scst/version'));
		} else {
			$out = [];
			@exec('modinfo -F version scst 2>/dev/null', $out, $ret);
			if ($ret === 0 && !empty($out[0])) {
				$installedVersion = trim($out[0]);
			}
		}

		$baseDir = '/usr/local/src/scst';
		$files = glob($baseDir . '/*/scst/include/scst_const.h');

		if ($files === false) {
			return [];
		}

		$result = [];

		foreach ($files as $file) {
			$dirPath = dirname($file, 3);
			$content = @file_get_contents($file);

			if ($content !== false && preg_match('/#define\s+SCST_VERSION_NAME\s+"([^"]+)"/', $content, $matches)) {
				$version = $matches[1];

				// For OMV >= 8, show only SCST versions >= 3.11 (including 3.11.0-pre)
				if ($isOmv8OrNewer && version_compare($version, '3.11.0-dev', '<')) {
					continue;
				}

				$result[] = [
					'dir_path'  => $dirPath,
					'name'      => basename($dirPath),
					'version'   => $version,
					'installed' => ($installedVersion !== '' && $version === $installedVersion)
				];
			}
		}

		return $result;
	}

	
    public function getScstVersions($params, $context){
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

        $url = "https://api.github.com/repos/SCST-project/scst/tags";

        $contextOptions = stream_context_create([
            "http" => [
                "method" => "GET",
                "header" => "User-Agent: OpenMediaVault-SCST-Plugin\r\n",
                "timeout" => 10
            ]
        ]);

        $response = @file_get_contents($url, false, $contextOptions);

        if ($response === false) {
            throw new \OMV\Exception("Failed to fetch SCST versions from GitHub API.");
        }

        $tags = json_decode($response, true);
        if (!is_array($tags)) {
            throw new \OMV\Exception("Invalid response format received from GitHub API.");
        }

        $result = [];
        foreach ($tags as $tag) {
            $name = $tag["name"] ?? "";
            // Filter only version release tags (e.g., v3.10, v3.9).
            if (str_starts_with($name, "v")) {
                $result[] = [
                    "version" => $name
                ];
            }
        }
        return $result;
    }

    public function downloadScst($params, $context){
        // Validate the RPC caller context (administrator role required).
        $this->validateMethodContext($context, [
            "role" => OMV_ROLE_ADMINISTRATOR
        ]);

        // Run the download, version detection, and extraction as a background task.
        return $this->execBgProc(function ($bgStatusFilename, $bgOutputFilename) {
            $baseDir = "/usr/local/src/scst";
            $ghRepo = "https://github.com" . "/SCST-project/scst";

            // 1. Queue 'master' (current pre-release) first so official release tags take precedence if versions match.
            $urls = [
                $ghRepo . "/archive/refs/heads/master.tar.gz"
            ];

            // 2. Fetch all release and pre-release tags >= 3.10 from the GitHub tags page.
            $tagsHtml = shell_exec(sprintf(
                "wget -qO- --tries=2 --timeout=15 %s 2>/dev/null",
                escapeshellarg($ghRepo . "/tags")
            ));

            $foundTags = [];
            if (is_string($tagsHtml) && preg_match_all('#/SCST-project/scst/releases/tag/([^"\'>\s]+)#', $tagsHtml, $matches)) {
                foreach (array_unique($matches[1]) as $rawTag) {
                    $tag = urldecode($rawTag);
                    if (preg_match('/^v?(3\.([1-9][0-9]+)|[4-9]\.[0-9]+|[1-9][0-9]+\.[0-9]+)(.*)$/', $tag)) {
                        $foundTags[] = $tag;
                    }
                }
            }

            // Fallback to ensure v3.10 is included even if parsing the tags page fails.
            if (!in_array("v3.10", $foundTags, true) && !in_array("3.10", $foundTags, true)) {
                $foundTags[] = "v3.10";
            }

            // Sort tags in ascending order (v3.10 -> v3.11 -> v3.12) so the latest release is processed last.
            usort($foundTags, 'version_compare');

            foreach ($foundTags as $tag) {
                $urls[] = $ghRepo . "/archive/refs/tags/" . rawurlencode($tag) . ".tar.gz";
            }

            $scriptLines = [
                'set -e',
                'BASE_DIR=$1',
                'shift',
                'TMP_DIR="$BASE_DIR/.tmp_extract"',
                'ARCHIVE_FILE="$BASE_DIR/.tmp_scst.tar.gz"',
                'mkdir -p "$BASE_DIR"',
                'for URL in "$@"; do',
                '    rm -rf "$TMP_DIR" "$ARCHIVE_FILE"',
                '    mkdir -p "$TMP_DIR"',
                '    echo "=== Downloading: $URL ==="',
                '    if ! wget -nv --tries=2 --timeout=15 -O "$ARCHIVE_FILE" "$URL"; then',
                '        echo "WARNING: Failed to download $URL, skipping..."',
                '        rm -rf "$TMP_DIR" "$ARCHIVE_FILE"',
                '        continue',
                '    fi',
                '    tar -xzf "$ARCHIVE_FILE" -C "$TMP_DIR" --strip-components=1',
                '    rm -f "$ARCHIVE_FILE"',
                '    CONST_H="$TMP_DIR/scst/include/scst_const.h"',
                '    VER_NAME=$(grep -E \'^#define[[:space:]]+SCST_VERSION_NAME[[:space:]]+\' "$CONST_H" | sed -E \'s/.*"([^"]+)".*/\\1/\')',
                '    VER_SUFFIX=$(grep -E \'^#define[[:space:]]+SCST_VERSION_STRING_SUFFIX[[:space:]]+\' "$CONST_H" | sed -E \'s/.*"([^"]*)".*/\\1/\')',
                '    DETECTED_VER="${VER_NAME}${VER_SUFFIX}"',
                '    if [ -z "$DETECTED_VER" ]; then',
                '        echo "ERROR: Could not detect SCST version"',
                '        rm -rf "$TMP_DIR"',
                '        exit 1',
                '    fi',
                '    TARGET_DIR="$BASE_DIR/$DETECTED_VER"',
                '    echo "=== Replacing $TARGET_DIR ==="',
                '    rm -rf "$TARGET_DIR"',
                '    mv "$TMP_DIR" "$TARGET_DIR"',
                'done',
                'echo "=== All versions synced ==="'
            ];

            $escapedArgs = array_map('escapeshellarg', array_merge([$baseDir], $urls));
            $cmd = sprintf(
                "bash -c %s _ %s",
                escapeshellarg(implode("\n", $scriptLines)),
                implode(" ", $escapedArgs)
            );

            // Execute and stream stdout/stderr directly to the OMV UI task dialog.
            $exitStatus = $this->exec($cmd, $output, $bgOutputFilename);
            if ($exitStatus !== 0) {
                throw new \OMV\ExecException($cmd, $output, $exitStatus);
            }

            return $output;
        });
    }
		
    public function installScst($params, $context) {
        // Validate the RPC caller context (administrator role required).
        $this->validateMethodContext($context, [
            "role" => OMV_ROLE_ADMINISTRATOR
        ]);

        $realBase = realpath("/usr/local/src/scst");
        $realTarget = is_string($params["dir_path"] ?? null) ? realpath($params["dir_path"]) : false;
        if ($realBase === false || $realTarget === false || !str_starts_with($realTarget, $realBase . "/") || !is_dir($realTarget)) {
            throw new \OMV\Rpc\Exception("Invalid or missing SCST source directory: " . ($params["dir_path"] ?? ""));
        }
        $forceRebuild = !empty($params["force"]) ? "1" : "0";
        $arch = php_uname('m');
        $script = in_array($arch, ['x86_64', 'amd64'], true)
            ? "/usr/sbin/omv-scst-install-x86"
            : "/usr/sbin/omv-scst-install-arm";

        return $this->execBgProc(function ($bgStatusFilename, $bgOutputFilename) use ($script, $realTarget, $forceRebuild) {
            $cmd = new \OMV\System\Process($script, [$realTarget, $forceRebuild]);
            $cmd->setRedirect2to1();
            $cmd->setEnv("DEBIAN_FRONTEND", "noninteractive");
            $cmd->setEnv("APT_LISTCHANGES_FRONTEND", "none");
            if (0 !== ($exitStatus = $this->exec($cmd, $output, $bgOutputFilename))) {
                $errLines = array_filter($output, fn($line) =>
                    str_starts_with(trim($line), 'ERROR:') ||
                    str_starts_with(trim($line), 'WARNING:') ||
                    str_starts_with(trim($line), 'ACTION:')
                );
                $msg = !empty($errLines)
                    ? implode("\n", $errLines)
                    : "SCST build/install failed (exit code {$exitStatus}). Check the task output window for details.";
                throw new \OMV\Rpc\Exception($msg);
            }
            return $output;
        });
    }

	public function getLinkSpeed($tgtName, $context) {
		$drv = $this->getDriverTgt(['targets' => $tgtName], $context);
		if (!$drv) return "";

		$tgtPath = "/sys/kernel/scst_tgt/targets/{$drv}/{$tgtName}";

		if ($drv === "iscsi") {
			$portalInfo = $this->listPortalTgt(['target' => $tgtName], $context);
			$ports = $portalInfo['ports'] ?? "all";
			$items = [];

			if (is_array($ports) && !empty($ports)) {
				// Fetch all configured IP addresses once to preserve exact portal order
				$allAddrs = @shell_exec("ip -o addr show 2>/dev/null") ?: "";
				foreach ($ports as $ip) {
					$escapedIp = preg_quote($ip, '/');
					if (preg_match('/^\d+:\s+([^:\s@]+).*?\binet\s+' . $escapedIp . '\b/m', $allAddrs, $m)) {
						$items[] = ['iface' => next($m)];
					} else {
						$items[] = ['down' => true];
					}
				}
			} else {
				// If 'all' portals allowed, collect all global IPv4 interfaces
				$ipOut = @shell_exec("ip -o -4 addr show scope global 2>/dev/null");
				if ($ipOut && preg_match_all('/^\d+:\s+([^:\s@]+)/m', $ipOut, $m)) {
					foreach (array_unique(next($m)) as $iface) {
						$items[] = ['iface' => $iface];
					}
				}
			}

			$speeds = [];
			$seenIfaces = [];
			foreach ($items as $item) {
				if (!empty($item['down'])) {
					$speeds[] = "Linkdown";
					continue;
				}

				$iface = $item['iface'];
				// Resolve physical interface if using a bridge
				if (is_dir("/sys/class/net/{$iface}/brif")) {
					$br = array_diff(scandir("/sys/class/net/{$iface}/brif"), ['.', '..']);
					if (!empty($br)) $iface = reset($br);
				}
				// Resolve first slave interface if using bonding
				if (file_exists("/sys/class/net/{$iface}/bonding/slaves")) {
					$slaves = explode(' ', trim(file_get_contents("/sys/class/net/{$iface}/bonding/slaves")));
					$firstSlave = reset($slaves);
					if ($firstSlave !== false && $firstSlave !== '') {
						$iface = $firstSlave;
					}
				}

				// Skip duplicate physical adapter if multiple portal IPs share the same NIC
				if (isset($seenIfaces[$iface])) continue;
				$seenIfaces[$iface] = true;

				$operState = file_exists("/sys/class/net/{$iface}/operstate")
					? strtolower(trim(file_get_contents("/sys/class/net/{$iface}/operstate")))
					: "";

				if ($operState === "down" || $operState === "lowerlayerdown") {
					$speeds[] = "Linkdown";
					continue;
				}

				if (file_exists("/sys/class/net/{$iface}/speed")) {
					$spd = (int)trim(file_get_contents("/sys/class/net/{$iface}/speed"));
					$speeds[] = ($spd > 0)
						? (($spd >= 1000) ? ((int)($spd / 1000) . " Gbps") : "{$spd} Mbps")
						: "Linkdown";
				}
			}

			return !empty($speeds) ? implode(', ', $speeds) : "Linkdown";
		}

		// Fibre Channel and other target drivers
		$cleanTgt = strtolower(str_replace(':', '', $tgtName));
		foreach ((glob('/sys/class/fc_host/host*') ?: []) as $hostDir) {
			if (!file_exists("{$hostDir}/port_name")) continue;
			$hostWwn = strtolower(preg_replace('/^0x/i', '', trim(file_get_contents("{$hostDir}/port_name"))));
			if ($hostWwn === $cleanTgt) {
				$spd = file_exists("{$hostDir}/speed") ? trim(file_get_contents("{$hostDir}/speed")) : '';
				$st = file_exists("{$hostDir}/port_state") ? trim(file_get_contents("{$hostDir}/port_state")) : '';

				if ($spd === '' || strtolower($spd) === 'unknown') {
					return $st;
				}
				return ($st !== '') ? "{$spd} ({$st})" : $spd;
			}
		}
		if (file_exists("{$tgtPath}/fabric_port_speed")) return trim(file_get_contents("{$tgtPath}/fabric_port_speed"));
		if (file_exists("{$tgtPath}/speed")) return trim(file_get_contents("{$tgtPath}/speed"));
		return "";
	}
	
	public function new_Nun($params, $context) {
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);
		if (!is_null($params['num_array'])) {
			$num_array_ints = array_map('intval', $params['num_array']);
			$max_num = max($num_array_ints) + 1;				
			for ($i = 0; $i <= $max_num; $i++) {			
				if (!in_array($i, $num_array_ints, true)){
					$num = $i;
					return $i;
				}
			}
		}		
	}

	/**
	* Formatting bytes into a UI-friendly format (GB, TB)
	*/
	
	private function formatBytes(float $bytes, int $precision = 2): string {
		if ($bytes <= 0) {
			return "0 B";
		}
		$units = ['B', 'KB', 'MB', 'GB', 'TB', 'PB'];
		$pow = floor(log($bytes) / log(1024));
		$pow = min($pow, count($units) - 1);    
		$bytes /= pow(1024, $pow);    
		return round($bytes, $precision) . ' ' . $units[$pow];
	}
	
	function getIQN($params, $context) {
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);
		
		// Validate service state before loading the form
		if (!$this->getServiceState($params, $context)) {
			throw new \OMV\Rpc\Exception(
				"The SCST service is not running!"
			);
		}		
		
		$currentDate = date('Y-m');
		$currentTime = date('His');		
		return [
        "targets" => "iqn.".$currentDate.".openmediavault:"
		];
	}

	/**
	* Remove Device Mapper (LVM) partitions/holders for a device.
	*/
    public function delLpart($params, $context) {
        // Validate the RPC caller context.
        $this->validateMethodContext($context, [
            "role" => OMV_ROLE_ADMINISTRATOR
        ]); 

        // Path to the device
        $realDevicePath = realpath($params);
        if (!$realDevicePath || strpos($realDevicePath, '/dev/') !== 0) {
             // The device does not exist or is not a system device.
			return;
        }
        $kname = basename($realDevicePath);
        // Find all dependent dm-devices
		// If it is a base disk (sdb), its dependent LVM volumes are located in /sys/block/sdb/holders/
		// If it is already a dm-device, its holders are located in /sys/block/dm-X/holders/
        $holdersDir = "/sys/block/{$kname}/holders";
        $dmDevicesToRemove = [];

        if (is_dir($holdersDir)) {
            $files = scandir($holdersDir);
            foreach ($files as $file) {
                if ($file === '.' || $file === '..') {
                    continue;
                }
                // Verify that it is indeed a device (starts with dm-)
                if (strpos($file, 'dm-') === 0) {
                    $dmDevicesToRemove[] = $file;
                }
            }
        }

        // Remove the discovered Device Mapper devices.
        foreach ($dmDevicesToRemove as $dmDev) {
            // For dmsetup remove we pass the name dm-X without the /dev/ prefix
            $cmdArgs = [
                'remove',$dmDev
            ];
            
            $cmd = new \OMV\System\Process('dmsetup', $cmdArgs);
			$cmd->setRedirect2to1();
			$cmd->execute($output);	
        }
    }	
	
	/**
	* All targets in the system
	*/
	public function listTargets($params, $context) {
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);
		
		$mpath = '/sys/kernel/scst_tgt/targets/';
		$result = [];

		// Define only the required drivers (iSCSI and QLogic FC)
		$allowedDrivers = ['iscsi', 'qla2x00t'];    

		foreach ($allowedDrivers as $driver) {
			$driverPath = $mpath . $driver . '/';
			if (!is_dir($driverPath)) continue;

			// Get the list of targets inside the driver directory, excluding system files
			$targets = array_diff(scandir($driverPath), ['.', '..', 'mgmt', 'trace_level', 'version']);
			foreach ($targets as $target) {
				$targetPath = $driverPath . $target . '/';
				if (!is_dir($targetPath)) continue;
				
				// Determine the target operational status (enabled/disabled)
				$enabledFile = $targetPath . 'enabled';
				if (is_file($enabledFile)) {
					$enabledStatus = (trim(file_get_contents($enabledFile)) === '1');
				}
				
				// Append the structured target data into the flat result array
				$result[] = [
					'driver' => $driver,
					'targets'   => $target,
					'enabled' => boolval($enabledStatus)
				];
			}
		}
		return $result;
	}

	/**
	* Network interfaces and their IP addresses
	*/	
	function getListIp($params, $context) {
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

		// Network interface objects from the OMV database
		$db = \OMV\Config\Database::getInstance();
		$objects = $db->get("conf.system.network.interface");

		$result = [];
		//Get network interface IP addresses
		foreach ($objects as $objectv) {
			$objectAssoc = $objectv->getAssoc();
			$deviceName = $objectAssoc['devicename'] ?? '';
			$interfaceType = $objectAssoc['type'] ?? 'unknown';

			if (empty($deviceName)) continue;
			if (!is_dir("/sys/class/net/{$deviceName}")) continue;

			// Create a local socket bound to a specific interface (SO_BINDTODEVICE)
			$socket = @socket_create(AF_INET, SOCK_DGRAM, SOL_UDP);
			if ($socket !== false) {
            // Bind the socket to the interface name
			if (@socket_setopt($socket, SOL_SOCKET, SO_BINDTODEVICE, $deviceName)) {
                //Reading the system ioctl (SIOCGIFADDR)
					if (function_exists('net_get_interfaces')) {
                    $interfaces = @net_get_interfaces();
						if (isset($interfaces[$deviceName]['unicast'])) {
							foreach ($interfaces[$deviceName]['unicast'] as $address) {
								if (isset($address['family']) && $address['family'] === 2) { // AF_INET
									$ip = $address['address'];
									$result[] = [
										"devicename" => "{$deviceName}[{$interfaceType}] {$ip}",
										"ports" => $ip
									];
								}
							}
						}
					}
				}
				socket_close($socket);
			}
		}
		return $result;
	}

	/**
	* Searching for a driver for the selected target
	* ($params['targets'])
	*/

	public function getDriverTgt($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);		
		if (!empty($params['targets'])){
			$mpath = '/sys/kernel/scst_tgt/targets';
			$drivers = array_diff(scandir($mpath), ['.', '..']);		
			foreach ($drivers as $driver) {
				$targetPath = $mpath . '/' . $driver . '/' . $params['targets'];
				if (is_dir($targetPath)) {
					return $driver;
				}		
			}
		}
		return null;			
	}
		
	public function listPortalTgt($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);	
		$target = trim($params['target']);
		$driver = $this->getDriverTgt(['targets' => $target], $context);
		$targetPath = "/sys/kernel/scst_tgt/targets/{$driver}/{$target}";
		$ports = "all"; 

		if ($driver === "iscsi") {
			$portalFiles = glob($targetPath . '/allowed_portal*');
			$foundPortals = [];

			if ($portalFiles !== false) {
				foreach ($portalFiles as $file) {
					if (is_readable($file)) {
						$lines = file($file, FILE_IGNORE_NEW_LINES | FILE_SKIP_EMPTY_LINES);
						foreach ($lines as $line) {
							$line = trim($line);
							if (preg_match('/^[0-9.]+$/', $line)) {
								$foundPortals[] = $line;
							}
						}
					}
				}
			}
			if (!empty($foundPortals)) $ports = $foundPortals;
		} else {
			// For non-iSCSI drivers (FC, SRP, etc.)
			$modelPath = $targetPath . "/host/model_name";
			if (is_readable($modelPath)) {
				$ports = trim(file_get_contents($modelPath));
				if ($ports === "") {
					$ports = "unknown";
				}
			} else {
				$ports = "n/a";
			}
		}	
		return ['ports' => $ports];
	}	

	/**
	* Outputs groups and their associated targets
	*/				
	public function listTgtGroups($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

		$mpath = '/sys/kernel/scst_tgt/targets/*/*/ini_groups/*';
		$gl_path = glob($mpath, GLOB_ONLYDIR);

		if ($gl_path === false || empty($gl_path)) {
			return null;
		}

		$result = [];
		foreach ($gl_path as $i_dir) {
			$sel_path = explode('/', $i_dir);
			// The exact path structure guarantees fixed positions:
			$group = end($sel_path);                           // Last element
			$target = $sel_path[count($sel_path) - 3];         // 3 element from the end

			$enFile = dirname(dirname($i_dir)) . '/enabled';
			$isActive = file_exists($enFile) && trim(file_get_contents($enFile)) === '1';

			if (!isset($params['gr_name']) || $params['gr_name'] === $group) {
				if (isset($result[$group])) {
					// Merge targets with a comma if the group name is duplicated
					$result[$group]['targets'] .= ',' . $target;
					if ($isActive) {
						$result[$group]['active'] = true;
					}
				} else {
					$result[$group] = [
						'gr_name' => $group,
						'targets' => $target,
						'active'  => $isActive
					];
				}
			}
		}

		return array_values($result);
	}
	
	public function listIniGroups($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);
			
		//DRIVERS/TARGETS/ini_groups/GROUPS|--/luns/LUNS
		//                                 |--/initiators/INITIATORS
		if (empty($params['gr_name'])){
			return null;
		}
		
		if (empty($params['targets'])){
			$targets = '*';
		} else {
			$targets = $params['targets'];
		}
		$mpath = '/sys/kernel/scst_tgt/targets';
		$mpath = $mpath . '/*/'.$targets.'/ini_groups/'.$params['gr_name'].'/initiators/*';		
		$gl_path = glob($mpath, GLOB_NOSORT);
		
		if ($gl_path === false || empty($gl_path)) {
			return null;
		}		
		$initiators = [];
		foreach ($gl_path as $i_path) {
			$item = end(explode('/', $i_path));
                if ($item !== '.' && $item !== '..' && $item !== 'mgmt') {
					$initiators[] = $item;
                }
        }	
		return array_values(array_unique($initiators));
	}
	
	public function listLunsGroups($params, $context) {
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

		if (empty($params['gr_name'])) {
			return null;
		}
		$targets = empty($params['targets']) ? '*' : $params['targets'];
		$mpath = '/sys/kernel/scst_tgt/targets/*/' . $targets . '/ini_groups/' . $params['gr_name'] . '/luns/*';
		$gl_path = glob($mpath, GLOB_ONLYDIR);

		if ($gl_path === false || empty($gl_path)) {
			return null;
		}

		$result = [];
		foreach ($gl_path as $i_path) {
			$num_luns = basename($i_path);
			$name_luns = file($i_path . '/device/prod_id');
			
			// Status read_only
			$read_only = 0;
			$ro_file = $i_path . '/read_only';
			if (is_readable($ro_file)) {
				$ro_val = trim(file_get_contents($ro_file));
				$read_only = (strpos($ro_val, '1') === 0) ? 1 : 0;
			}

			$result[] = [
				'num_luns'  => $num_luns,
				'name_luns' => trim($name_luns[0]),
				'read_only' => $read_only
			];
		}

		return array_values(array_unique($result, SORT_REGULAR));
	}	
	
	function getTableTargets($params, $context) {
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

		$result = [];
		$targets = $this->listTargets($params, $context);
		foreach ($targets as $i_target) {			
			$ports = $this->listPortalTgt(['target' => $i_target['targets']], $context);
			$speed = $this->getLinkSpeed($i_target['targets'], $context);
			$result[] = [
				'driver'  => $i_target['driver'],
				'ports'   => $ports['ports'],				
				'targets' => $i_target['targets'],					
				'enabled' => $i_target['enabled'],					
				'link'    => $speed
			];			
		}
		return $result;
	}	
		
	function addTargets($params, $context) {
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);

		//Activaite driver
		$cmdArgs = [
			'-set_drv_attr', 'iscsi',
			'-attributes', 'enabled=1',
			'-noprompt'
		];
		$cmd = new \OMV\System\Process('scstadmin',$cmdArgs);
		$cmd->setRedirect2to1();
		$cmd->execute($output);
				 
		if($params['action']==='create'){		
			//Create new target
			$cmdArgs = [
				'-add_target',  escapeshellarg($params['targets']),
				'-driver', 		escapeshellarg($params['driver']),
				'-noprompt'
			];
			$cmd = new \OMV\System\Process('scstadmin',$cmdArgs);
			$cmd->setRedirect2to1();
			$cmd->execute($output);									
		}else{
			//When editing, we delete all previously available ports
			$arr_port = $this->listPortalTgt(['target' => $params['targets']], $context);
			foreach($arr_port['ports'] as $i_ports){
				if(!empty($i_ports)){
					$cmdArgs = [
						'-rem_tgt_attr',  				escapeshellarg($params['targets']),
						'-driver', 						escapeshellarg($params['driver']),
						'-attributes',   escapeshellarg('allowed_portal=' . trim($i_ports)),
						'-noprompt'
					];
					$cmd = new \OMV\System\Process('scstadmin',$cmdArgs);
					$cmd->setRedirect2to1();
					$cmd->execute($output);					
				}			
			}				
		}
		// Once the target has been created, we add attributes (ports).
		foreach($params['ports'] as $i_ports){
			if(!empty($i_ports)){				
				$cmdArgs = [
					'-add_tgt_attr',  				escapeshellarg($params['targets']),
					'-driver', 						escapeshellarg($params['driver']),
					'-attributes',   escapeshellarg('allowed_portal=' . trim($i_ports)),
					'-noprompt'
				];
				$cmd = new \OMV\System\Process('scstadmin',$cmdArgs);
				$cmd->setRedirect2to1();
				$cmd->execute($output);	
			}
		}
	}

	function deleteTargets($params, $context) {
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);
		
		$cmdArgs = [
            '-rem_target',  	escapeshellarg($params['targets']),
            '-driver', 			escapeshellarg($params['driver']),
            '-noprompt'
        ];		
		$cmd = new \OMV\System\Process('scstadmin', $cmdArgs);
		$cmd->setRedirect2to1();		
		$cmd->execute($output);
	}
	
	function setStateTarget($params, $context) {
			// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);

		$targetPath = "/sys/kernel/scst_tgt/targets/".$params['driver']."/".$params['targets'];
		$timeout = 60;
		
		// Enable(Disable) new incoming connections
        $cmdArgs = [
            $params['state'],  	escapeshellarg($params['targets']),
            '-driver', 			escapeshellarg($params['driver']),
            '-noprompt'
        ];
        $cmd = new \OMV\System\Process('scstadmin', $cmdArgs);
        $cmd->setRedirect2to1();                
        $cmd->execute($output);
		
		if ($params['state']=='-disable_target'){    
			// Force close all active sessions
			$forceCloseFiles = @glob("$targetPath/sessions/*/force_close") ?: [];
			foreach ($forceCloseFiles as $file) {
				if (@is_writable($file)) {
					@file_put_contents($file, "1\n");
				}
			}

			//Wait for all pending I/O to complete and session directories to be removed
			$elapsed = 0;
			while (!empty(@glob("$targetPath/sessions/*", GLOB_ONLYDIR))) {
				if ($elapsed >= $timeout) {
					return false;
				}
				sleep(1);
				$elapsed++;
			}
		}
		return true;		
	}
	
	public function getImageDir($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

		// Collect all filenames currently used in SCST (from sysfs).
		$usedFilenames = [];
		foreach (glob('/sys/kernel/scst_tgt/devices/*/filename') ?: [] as $sf) {
			$val = trim(strtok((string)@file_get_contents($sf), "\r\n"));
			if ($val !== '') {
				$usedFilenames[$val] = true;
				if ($real = @realpath($val)) {
					$usedFilenames[$real] = true;
				}
			}
		}

		// Get the list of local mounted filesystems in OMV.
		$fsList = \OMV\Rpc\Rpc::call("FileSystemMgmt", "enumerateMountedFilesystems", [
			"includeroot" => false
		], $context);

		$networkFsTypes = ["nfs", "nfs4", "cifs", "smb", "smbfs", "fuse.sshfs", "fuse.rclone", "glusterfs", "ceph"];
		$result = [];

		foreach ($fsList as $fs) {
			if (in_array(strtolower($fs['type'] ?? ''), $networkFsTypes, true)) {
				continue;
			}

			$mountPath = $fs['mountpoint'] ?? '';
			if ($mountPath === '' || !is_dir($mountPath)) {
				continue;
			}

			$devName = $fs['canonicaldevicefile']
				?? (@realpath($fs['devicefile'] ?? '') ?: ($fs['devicefile'] ?? basename($mountPath)));
			$diskName = !empty($fs['label']) ? "{$fs['label']} ({$devName})" : $devName;

			$freeBytes = @disk_free_space($mountPath);
			$totalBytes = @disk_total_space($mountPath);

			if ($freeBytes !== false && $totalBytes !== false && $totalBytes > 0) {
				$freeSpace  = max(0, (float)$freeBytes);
				$totalSpace = max(0, (float)$totalBytes);
				$usedBytes  = max(0, $totalSpace - $freeSpace);
				$percentage = (int)round(($usedBytes / $totalSpace) * 100);
			} else {
				$freeSpace  = -1;
				$totalSpace = -1;
				$usedBytes  = -1;
				$percentage = -1;
			}

			try {
				$iterator = new \RecursiveIteratorIterator(
					new \RecursiveDirectoryIterator($mountPath, \FilesystemIterator::SKIP_DOTS),
					\RecursiveIteratorIterator::SELF_FIRST,
					\RecursiveIteratorIterator::CATCH_GET_CHILD
				);

				foreach ($iterator as $fileInfo) {
					if (!$fileInfo->isFile() || !in_array(strtolower($fileInfo->getExtension()), ["iso", "img"], true)) {
						continue;
					}

					$fullPath = $fileInfo->getPathname();
					if (isset($result[$fullPath])) {
						continue;
					}

					$realPath = $fileInfo->getRealPath();
					$inScst = isset($usedFilenames[$fullPath]) || ($realPath !== false && isset($usedFilenames[$realPath]));

					$result[$fullPath] = [
						"disk_name"   => $diskName,
						"filename"    => $fileInfo->getFilename(),
						"full_path"   => $fullPath,
						"size"        => $this->formatBytes((float)$fileInfo->getSize()),
						"free_space"  => $freeSpace,
						"total_space" => $totalSpace,
						"used_bytes"  => $usedBytes,
						"percentage" => $percentage,
						"used"        => $inScst
					];
				}
			} catch (\Exception $e) {
				continue;
			}
		}

		return array_values($result);
	}
	
	public function createDiskImage($params, $context) {
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

		// Validate the parameters of the RPC service method.
		$this->validateMethodParams($params, '{
			"type": "object",
			"properties": {
				"mountpoint": { "type": "string", "minLength": 1 },
				"filename": { "type": "string", "minLength": 1 },
				"size": { "type": "integer", "minimum": 1 }
			},
			"required": ["mountpoint", "filename", "size"]
		}');

		$mountDir = $params['mountpoint'];

		if (empty($mountDir) || !is_dir($mountDir)) {
			throw new \OMV\Exception("Mount point '%s' does not exist or is not mounted.", $mountDir);
		}

		$filename = basename(trim($params['filename']));
		if (empty($filename) || $filename === "." || $filename === "..") {
			throw new \OMV\Exception("Invalid file name.");
		}
		if (!preg_match('/\.img$/i', $filename)) {
			$filename .= ".img";
		}

		$fullPath = rtrim($mountDir, "/") . "/" . $filename;
		if (file_exists($fullPath)) {
			throw new \OMV\Exception("File '%s' already exists.", $fullPath);
		}

		$sizeGiB = (int)$params['size'];
		$requestedBytes = $sizeGiB * 1073741824;
		$freeBytes = @disk_free_space($mountDir);

		if ($freeBytes !== false && $requestedBytes > $freeBytes) {
			throw new \OMV\Exception(
				"Requested size (%s) exceeds available free space (%s) on '%s'.",
				$this->formatBytes((float)$requestedBytes),
				$this->formatBytes((float)$freeBytes),
				$mountDir
			);
		}

		$cmd = new \OMV\System\Process("fallocate", [
			"-l",
			escapeshellarg($sizeGiB . "G"),
			escapeshellarg($fullPath)
		]);
		$cmd->setRedirect2to1();
		$cmd->execute();

		chmod($fullPath, 0640);

		return [
			"dir_path" => $mountDir,
			"filename" => $filename,
			"size" => $this->formatBytes((float)$requestedBytes)
		];
	}

	public function delImagefile($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

		// Validate the parameters of the RPC service method.
		$this->validateMethodParams($params, '{
			"type": "object",
			"properties": {
				"full_path": { "type": "string", "minLength": 1 }
			},
			"required": ["full_path"]
		}');

		if (!@unlink($params['full_path'])) {
			throw new \OMV\Exception("Failed to delete image file '%s'.", $params['full_path']);
		}
	}
			
	/**
	 * Returns a list of SCST devices.
	 *parameters:('Name', 'Path', 'All')
	 *parameter 'Name' - Returns a list of SCST disk device names.
	 *parameter 'Path' - Returns a list of SCST disk device paths on the system.
	 *parameter 'All' 
	 *'name' SCST disk device name
	 *'filename' - The device path used in the /sys/kernel/scst_tgt/devices/filename
	 *'path' - disk devices in the system
	 */		
	public function listScstDevice($params, $context) {
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

		$result = [];
		$mpath = "/sys/kernel/scst_tgt/devices/";

		$arr_devices = scandir($mpath);		
		foreach ($arr_devices as $i_devices) {
			// Remove the newline character \n, [key], and any characters.
			if ($i_devices === '.' || $i_devices === '..' || str_contains($i_devices, ':')) {
				continue;
			}
        
			$devices_path = $mpath . $i_devices;
			$filename_path = $devices_path . "/filename";
			$handler_path  = $devices_path . "/handler";
			$size_path     = $devices_path . "/size";
			$filename = is_file($filename_path) ? file_get_contents($filename_path) : '';           
			// Remove the newline character \n, [key], and any characters.
			if ($filename !== "") {
				$filename = strtok($filename, "\n\r");
				$filename = trim($filename);
			}

			$realPath = "";
			if ($filename !== "") {
				$realPath = (is_file($filename) || is_link($filename)) ? realpath($filename) : $filename;
			}
			// Handler
			$handlerType = "unknown";
			if (is_link($handler_path)) {
				$linkTarget = readlink($handler_path);
				if ($linkTarget !== false) {
					$handlerType = basename($linkTarget);
				}
			}

			// Capacity
			$capacityRaw = is_file($size_path) ? trim(file_get_contents($size_path)) : '0';
			$capacityRaw = strtok($capacityRaw, "\n\r");
			$capacityFormatted = $this->formatBytes((float)$capacityRaw);

			// Result depending on the passed $params
			switch ($params) {
				case "Name":
					$result[] = $i_devices;
					break;
				case "Path":
					$result[] = $realPath;
					break;
				case "Handler":
					$result[] = $handlerType;
					break;
				case "All":
				default:
					$result[] = [
						"name"     => $i_devices,
						"filename" => $filename,
						"path"     => $realPath,
						"capacity" => $capacityFormatted,
						"handler"  => $handlerType,
					];
                break;
			}
		}
		return $result;
	}

    public function getTableDevice($params, $context){
        // Validate the RPC caller context.
        $this->validateMethodContext($context, [
            "role" => OMV_ROLE_ADMINISTRATOR
        ]);

        $result = [];
        $trimChars = " \t\n\r\0\x0B";

        // Get the list of devices in SCST service
        $arr_devices = $this->listScstDevice("All", $context);
        foreach ($arr_devices as $i_devices) {
            $devName = trim((string)($i_devices['name'] ?? ''), $trimChars);
            $handler = trim((string)($i_devices['handler'] ?? ''), $trimChars);
            $rawPath = trim((string)($i_devices['path'] ?? ''), $trimChars);

			$isUsed = false;
			$exportLinks = glob("/sys/kernel/scst_tgt/devices/{$devName}/exported/*", GLOB_NOSORT) ?: [];

			foreach ($exportLinks as $link) {
				$target = @readlink($link);
				if ($target !== false && !str_contains($target, 'copy_manager')) {
					$isUsed = true;
					break;
				}
			}

            $model = "";
            $vendor = "";

            if ($handler === 'vdisk_fileio') {
                $model = 'File Image';
                $vendor = 'SCST';
            } elseif ($rawPath !== '') {
                $realPath = realpath($rawPath) ?: $rawPath;
                $deviceName = basename($realPath); // e.g., "sda", "sdb1", "md0", "md0p1", "dm-0", "nvme0n1p1"

                // Resolve base block device name (strip partition suffix)
                $baseDeviceName = $deviceName;
                if (preg_match('/^(md\d+)(?:p\d+)?$/', $deviceName, $m)) {
                    $baseDeviceName = $m[1];
                } elseif (preg_match('/^(nvme\d+n\d+)(?:p\d+)?$/', $deviceName, $m)) {
                    $baseDeviceName = $m[1];
                } elseif (preg_match('/^(loop\d+)(?:p\d+)?$/', $deviceName, $m)) {
                    $baseDeviceName = $m[1];
                } elseif (preg_match('/^(dm-\d+)$/', $deviceName, $m)) {
                    $baseDeviceName = $m[1];
                } elseif (preg_match('/^([a-z]+)\d+$/', $deviceName, $m)) {
                    $baseDeviceName = $m[1];
                }

                $mdLevelPath = "/sys/block/{$baseDeviceName}/md/level";
                $dmNamePath  = "/sys/block/{$baseDeviceName}/dm/name";
                $dmUuidPath  = "/sys/block/{$baseDeviceName}/dm/uuid";
                $modelPath   = "/sys/block/{$baseDeviceName}/device/model";
                $vendorPath  = "/sys/block/{$baseDeviceName}/device/vendor";

                if (is_file($mdLevelPath)) {
                    // Linux Software RAID (mdadm)
                    $mdLevel = strtoupper(trim((string)@file_get_contents($mdLevelPath), $trimChars));
                    $model = $mdLevel !== "" ? $mdLevel : "Software RAID";
                    $vendor = "Linux MD";
                } elseif (is_file($dmNamePath)) {
                    // Device Mapper / LVM
                    $dmName = trim((string)@file_get_contents($dmNamePath), $trimChars);
                    $dmUuid = is_file($dmUuidPath) ? trim((string)@file_get_contents($dmUuidPath), $trimChars) : "";

                    if (str_starts_with($dmUuid, "LVM-")) {
                        // Split "vg--name-lv--name" on single hyphen not preceded/followed by another hyphen
                        $parts = preg_split('/(?<!-)-(?!-)/', $dmName, 2);
                        $vgName = isset($parts[0]) ? str_replace('--', '-', $parts[0]) : "";
                        $lvName = isset($parts[1]) ? str_replace('--', '-', $parts[1]) : $dmName;

                        $vendor = $vgName !== "" ? "LVM ({$vgName})" : "Linux LVM";
                        $model = $lvName !== "" ? "Logical Volume ({$lvName})" : "LVM Logical Volume";
                    } else {
                        $vendor = "Device Mapper";
                        $model = $dmName !== "" ? $dmName : "DM Device";
                    }
                } else {
                    if (is_file($modelPath)) {
                        $model = trim((string)@file_get_contents($modelPath), $trimChars);
                    }
                    if (is_file($vendorPath)) {
                        $vendor = trim((string)@file_get_contents($vendorPath), $trimChars);
                    } elseif (str_starts_with($baseDeviceName, "nvme")) {
                        $vendor = "NVMe";
                    } elseif (str_starts_with($baseDeviceName, "vd")) {
                        $vendor = "VirtIO";
                        if ($model === "") {
                            $model = "Block Device";
                        }
                    }
                }
            }

            $result[] = [
                "device"       => $devName,
                "capacity"     => $i_devices['capacity'],
                "model"        => $model,
                "vendor"       => $vendor,
                "dev_path"     => $rawPath,
                "dev_filename" => trim((string)($i_devices['filename'] ?? ''), $trimChars),
                "handler"      => $handler,
                "used"         => $isUsed
            ];
        }

        return $result;
    }
	
	function getStateDevice($params, $context) {	
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);
		// Validate service state before loading the form
		if (!$this->getServiceState($params, $context)) {
			throw new \OMV\Rpc\Exception(
				"The SCST service is not running!"
			);
		}		
	}
	
	function getDeviceCandidate($params, $context) {	
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);
      	  
		if ($params['handler'] === 'vdisk_blockio') {
			// Get list of device paths already used in the SCST service.
			$dev_scst = $this->listScstDevice("Path", $context);
			$result = [];

			// Collect all LVM Physical Volumes (including empty PVs without LVs)
			// and their parent block devices (e.g. /dev/sdb1 -> /dev/sdb).
			$lvmPvDevices = [];
			if (class_exists('\OMV\System\Storage\Lvm\PhysicalVolume')) {
				try {
					$pvs = \OMV\System\Storage\Lvm\PhysicalVolume::enumerate();
					if (is_array($pvs)) {
						foreach ($pvs as $pv) {
							$pvFile = is_object($pv) ? $pv->getDeviceFile() : (string)$pv;
							$realPv = realpath($pvFile) ?: $pvFile;
							if ($realPv !== '') {
								$lvmPvDevices[$realPv] = true;
								$pvKname = basename($realPv);
								$pvSysPath = "/sys/class/block/" . $pvKname;
								if (is_file($pvSysPath . "/partition")) {
									$realSys = realpath($pvSysPath);
									if ($realSys !== false) {
										$parentDev = "/dev/" . basename(dirname($realSys));
										$lvmPvDevices[$parentDev] = true;
									}
								}
							}
						}
					}
				} catch (\Throwable $e) {}
			}

			// Scan sysfs block directory to get all available devices instantly.
			$sys_blocks = glob('/sys/class/block/*');
			if (false === $sys_blocks) {
				return $result;
			}

			$mounts = @file_get_contents('/proc/mounts') ?: '';
			$swaps = file_exists('/proc/swaps') ? (@file_get_contents('/proc/swaps') ?: '') : '';

			foreach ($sys_blocks as $block_path) {
				$dev_name = basename($block_path);

				// Skip virtual and system-specific loop/ram devices.
				if (preg_match('/^(loop|ram|zram)/', $dev_name)) 
					continue;

				// Filter out partitions of standard drives (e.g., sda1, sdb2, nvme0n1p1).
				// Leave whole RAID arrays (md0) and LVM logical volumes (dm-0) intact.
				if (preg_match('/^(sd[a-z]+|nvme\d+n\d+p)\d+$/', $dev_name))
					continue;

				// Filter out sub-partitions of RAID arrays (e.g., md0p1, md0p2).
				if (preg_match('/^md\d+p\d+$/', $dev_name))
					continue;

				// Skip inactive RAID arrays (e.g., partially assembled md devices).
				if (str_starts_with($dev_name, 'md') && is_file($block_path . "/md/array_state")) {
					$arrayState = trim((string)@file_get_contents($block_path . "/md/array_state"));
					if ($arrayState === 'inactive' || $arrayState === 'clear') {
						continue;
					}
				}

				$deviceFile = "/dev/" . $dev_name;
				$realDeviceFile = realpath($deviceFile) ?: $deviceFile;

				// Skip devices that are already configured in SCST.
				if (in_array($deviceFile, $dev_scst) || in_array($realDeviceFile, $dev_scst))
					continue;

				// Skip devices initialized as LVM Physical Volumes (even if VG/LV is not created yet).
				if (isset($lvmPvDevices[$deviceFile]) || isset($lvmPvDevices[$realDeviceFile]))
					continue;

				// Collect device itself and all its partitions to check holders and RAID/LVM signatures.
				$checkDevs = [$realDeviceFile];
				$checkSysDirs = [$block_path];
				$realSysSelf = realpath($block_path);
				if ($realSysSelf !== false && is_dir($realSysSelf)) {
					foreach (glob($realSysSelf . "/" . $dev_name . "*") ?: [] as $partDir) {
						if (is_file($partDir . "/partition")) {
							$checkDevs[] = "/dev/" . basename($partDir);
							$checkSysDirs[] = $partDir;
						}
					}
				}

				// Check if the device OR any of its partitions is locked by a RAID or LVM ('holders').
				$hasHolders = false;
				foreach ($checkSysDirs as $sysDir) {
					if (is_dir($sysDir . "/holders")) {
						$holders = array_diff(scandir($sysDir . "/holders"), ['.', '..']);
						if (!empty($holders)) {
							$hasHolders = true;
							break;
						}
					}
				}
				if ($hasHolders)
					continue;

				// Check LVM2_member and linux_raid_member signatures on disk or its partitions.
				$isMember = false;
				foreach ($checkDevs as $chkDev) {
					$fsType = trim((string)@shell_exec("blkid -o value -s TYPE " . escapeshellarg($chkDev) . " 2>/dev/null"));
					if (in_array($fsType, ['LVM2_member', 'linux_raid_member'], true)) {
						$isMember = true;
						break;
					}
				}
				if ($isMember)
					continue;

				// Initialize the OMV StorageDevice object safely.
				try {
					$sd = \OMV\System\Storage\StorageDevice::getStorageDevice($deviceFile);
				} catch (\Throwable $e) {
					continue;
				}

				if (is_null($sd))
					continue;

				// Check if the device or any of its partitions are mounted or used as SWAP.
				$isMounted = false;
				$mountPattern = '#^' . preg_quote($realDeviceFile, '#') . '(\d+|p\d+)?\s#m';
				if (preg_match($mountPattern, $mounts) || preg_match($mountPattern, $swaps)) {
					$isMounted = true;
				} else {
					foreach ($checkDevs as $chkDev) {
						$mnt = trim((string)@shell_exec("findmnt -rn -S " . escapeshellarg($chkDev) . " 2>/dev/null"));
						if ($mnt !== '') {
							$isMounted = true;
							break;
						}
					}
				}

				if ($isMounted)
					continue;

				// Skip read-only hardware devices (like CD-ROMs).
				if (file_exists($block_path . "/ro")) {
					$ro_status = trim(file_get_contents($block_path . "/ro"));
					if ($ro_status === "1")
						continue;
				}

				// Check if the device is referenced/used by other OMV services in the configuration database.
				$db = \OMV\Config\Database::getInstance();
				if (true === $db->exists("conf.service", [
						"operator" => "stringContains",
						"arg0" => "devicefile",
						"arg1" => $deviceFile
					])) {
					continue;
				}

				// If the device passed all validation steps, it is a valid SCST candidate.
				try {
					$descSd = $sd;
					if ($sd instanceof \OMV\System\Storage\StorageDeviceScstHidden && str_starts_with($dev_name, 'dm-')) {
						$dmBackend = new \OMV\System\Storage\Backend\DM();
						$descSd = $dmBackend->getImpl($deviceFile);
					}
					$result[] = [
						"dev_filename" => $deviceFile,
						"description"  => $descSd ? $descSd->getDescription() : $sd->getDescription()
					];
				} catch (\Throwable $e) {
					continue;
				}
			}
		}
		
		if ($params['handler'] === 'vdisk_fileio') {
			$arr_img = $this->getImageDir($params, $context);
			foreach ($arr_img as $dev_img) {
				if (!$dev_img['used']) {
					$result[] = [
						"dev_filename" => $dev_img['full_path'],
						"description"  => $dev_img['filename']." ".$dev_img['size']." (".$dev_img['disk_name'].")"							
					];
				}			
			}
		}
		return $result;
	}
		
    public function setDevice($params, $context) {
        // Validate the RPC caller context.
        $this->validateMethodContext($context, [
            "role" => OMV_ROLE_ADMINISTRATOR
        ]);

        // Check if the device name is already in use in SCST.
        $scst_dev = $this->listScstDevice("Name", $context);
        if (in_array($params['device'], $scst_dev)) {
            throw new \OMV\Exception("This device name is already in use!");
        }

        $dev = "False";
        $attributes = "";
        $deviceFile = $params['dev_filename']; // e.g., '/dev/sdb'

        if ($params['handler'] === 'vdisk_fileio') {
            $attributes = "filename={$deviceFile}";
            $dev = "True";
        } else {
            // Get the actual path to the device, resolving symlinks.
            $realDevicePath = realpath($deviceFile);
            if (!$realDevicePath || strpos($realDevicePath, '/dev/') !== 0) {
                throw new \OMV\Exception("Device file not found or invalid: " . $deviceFile);
            }

            // Get short kernel name (e.g., 'sdb' or 'dm-2').
            $kname = basename($realDevicePath);  
            
            // Determine the device type based on its kernel name.
            $devType = "unknown";
            $sysBlockPath = "/sys/block/" . $kname;
  	  
            if (strpos($kname, 'dm-') === 0) {
                // Device Mapper (LVM, encrypted volumes, etc.)
                $devType = "dm";
                if (file_exists("{$sysBlockPath}/dm/uuid")) {
                    $dmUuid = file_get_contents("{$sysBlockPath}/dm/uuid");
                    if (strpos($dmUuid, 'LVM-') === 0) {
                        $devType = "lvm";
                    }
                }
            } elseif (strpos($kname, 'md') === 0) {
                $devType = "raid";
            } elseif (strpos($kname, 'nvme') === 0) {
                $devType = "nvme";
            } elseif (strpos($kname, 'sd') === 0) {
                $devType = "sd";
            }

            // Handle LVM/DM specific logic.
            if ($devType === "lvm" || $devType === "dm") {
                // If it is an LVM logical volume, delete inner partitions before use.
                $this->callMethod("delLpart", $deviceFile, $context);
                $dev = $deviceFile;
            } else {
                // Check whether the disk is currently used as an LVM Physical Volume (PV).
                // If a raw disk/partition is a PV, sysfs lists LVM components in the 'holders' directory.
                $isLvmPv = false;
                $holdersPath = "/sys/class/block/{$kname}/holders";
                if (file_exists($holdersPath) && is_dir($holdersPath)) {
                    $holders = array_diff(scandir($holdersPath), ['.', '..']);
                    foreach ($holders as $holder) {
                        if (strpos($holder, 'dm-') === 0) {
                            $isLvmPv = true;
                            break;
                        }
                    }
                }

                if ($isLvmPv) {
                    throw new \OMV\Exception("This device is used in the LVM module!");
                }

                // Resolve persistent paths using /dev/disk/by-id/.
                $byIdDir = '/dev/disk/by-id/';
                $canonicalPath = "";           
                if (is_dir($byIdDir)) {
                    $files = scandir($byIdDir);
                    $matchedLinks = [];
                    foreach ($files as $file) {
                        if ($file === '.' || $file === '..' || strpos($file, '-part') !== false) {
                            continue;
                        }
                        // Read the symlink destination.
                        $linkTarget = readlink($byIdDir . $file);
                        if ($linkTarget && basename($linkTarget) === $kname) {
                            $matchedLinks[] = $byIdDir . $file;
                        }
                    }

                    // Prioritize specific stable IDs (RAID names, WWNs, NVMe IDs).
                    foreach ($matchedLinks as $link) {
                        if ($devType === "raid" && strpos($link, '/md-name-') !== false) {
                            $canonicalPath = $link;
                            break;
                        }
                        if (strpos($link, '/wwn-') !== false) {
                            $canonicalPath = $link;
                            break;
                        }
                        if (strpos($link, '/nvme-') !== false) {
                            $canonicalPath = $link;
                            break;
                        }
                    }                
                    if (empty($canonicalPath) && !empty($matchedLinks)) {
                        $canonicalPath = $matchedLinks[0];
                    }
                }
                $dev = !empty($canonicalPath) ? $canonicalPath : $realDevicePath;
            }
            $attributes = "filename={$dev}";
        }

		if ($params['handler']==='vdisk_fileio'){
			$attributes = $attributes.',blocksize=4096,async=1,o_direct=1,rotational=0';
		}
        // Execute the SCST configuration change if validation passed.
        if ($dev !== "False") {
            $cmdArgs = [
                '-open_dev',   escapeshellarg($params['device']),
                '-handler',    escapeshellarg($params['handler']),
                '-attributes', escapeshellarg($attributes)
            ];           
            $cmd = new \OMV\System\Process('scstadmin', $cmdArgs);
            $cmd->setRedirect2to1();
            $cmd->execute($output);
        }
    }

    /**
     * Delete an SCST device.
     */
    public function deleteDevice($params, $context) {
        // Validate the RPC caller context.
        $this->validateMethodContext($context, [
            "role" => OMV_ROLE_ADMINISTRATOR
        ]);

        // 1. Closing the device in SCST
        $cmdArgs = [
            '-close_dev', escapeshellarg($params['dev_name']),
            '-handler',   escapeshellarg($params['handler']),
            '-noprompt'
        ];        
        $cmd = new \OMV\System\Process('scstadmin', $cmdArgs);
		$cmd->setRedirect2to1();
        $cmd->execute($output);

        //Checking the device type for LVM
        $isLvm = false;
        $deviceFile = $params['dev_filename'];
        $realDevicePath = realpath($deviceFile);
        if ($realDevicePath && strpos($realDevicePath, '/dev/') === 0) {
            $kname = basename($realDevicePath);
            $sysBlockPath = "/sys/block/" . $kname;           
            if (strpos($kname, 'dm-') === 0 && file_exists("{$sysBlockPath}/dm/uuid")) {
                $dmUuid = file_get_contents("{$sysBlockPath}/dm/uuid");
                if (strpos($dmUuid, 'LVM-') === 0) {
                    $isLvm = true;
                }
            }
        }

        // If it was LVM and the device has been successfully removed from SCST, wipe the partitions.
        if ($isLvm) {
           $this->callMethod("delLpart", $deviceFile, $context);
        }
		
        // Updating the disk partition table
		if ($realDevicePath && !$isLvm) {
            $partprobeArgs = [escapeshellarg($realDevicePath)];
            $cmd = new \OMV\System\Process('partprobe', $partprobeArgs);
			$cmd->setRedirect2to1();
			$cmd->execute($output);
        }
    }

	public function expandDevice($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);

		// Validate the parameters of the RPC service method.
		$this->validateMethodParams($params, '{
			"type": "object",
			"properties": {
				"dev_name": { "type": "string", "minLength": 1 }
			},
			"required": ["dev_name"]
		}');

		$cmdArgs = [
			'-resync_dev',
			escapeshellarg($params['dev_name']),
			'-noprompt'
		];

		$cmd = new \OMV\System\Process('scstadmin', $cmdArgs);
		$cmd->setRedirect2to1();
		$cmd->setQuiet(true);
		$cmd->execute($output, $exitStatus);

		if ($exitStatus !== 0 && strpos(implode("\n", $output), 'All done.') === false) {
			throw new \OMV\Exception(
				"Failed to resync device '%s': %s",
				$params['dev_name'],
				implode("\n", $output)
			);
		}

		return sprintf(
			gettext("Device '%s' has been successfully resynced."),
			$params['dev_name']
		);
	}

	function getStateGroups($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
			"role" => OMV_ROLE_ADMINISTRATOR
		]);
		// Validate service state before loading the form
		if (!$this->getServiceState($params, $context)) {
			throw new \OMV\Rpc\Exception(
				"The SCST service is not running!"
			);
		}		
	}

	function getTableGroups($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);

		$result = [];
		$groups = $this->listTgtGroups($params, $context);	
		foreach ($groups as $i_groups) {
			$targets = explode(',', $i_groups['targets']);			
			$initiators = $this->listIniGroups(['gr_name' => $i_groups['gr_name']], $context);
			$name_luns = [];
			$lunsArray = $this->listLunsGroups(['gr_name' => $i_groups['gr_name']], $context);
			if (!is_null($lunsArray)) 
				$name_luns = array_column($lunsArray,'name_luns');
				
			$test = [
				$i_groups['gr_name'],
				$targets,
				$initiators,
				$name_luns
			];
			
			$state = (count(array_filter($test)) === count($test)) ? 'Active' : 'Incomplete';
			if (($state==='Active')&& !$i_groups['active']) {
				$state = 'Inactive';
			}
			$result[] = [				
				'gr_name' => $i_groups['gr_name'],
				'targets' => $targets,
				'initiators' => $initiators,
				'device' => $name_luns,
				'state' => $state
			];
		}
		return $result;
    }
		
	function getListEditGroups($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);
		$result = [];		
		$status = trim($params['status']);
		$gr_name = trim($params['gr_name']);
		$action = trim($params['action']);
		$tgt_groups = $this->listTgtGroups(['gr_name' => $gr_name], $context);		
		$targets = explode(',', $tgt_groups[0]['targets']);
		$all_targets = $this->listTargets($params, $context);

		if ( $status === 'group') {
		//New group			
			foreach ($all_targets as $i_target) {
				$result[] = [
					'sel_value' => $i_target['targets']
				];		
			}
			return $result;	
		}
		if ( $action === 'Add') {
			//List all targets		
			if ( $status === 'targets') {		
				foreach ($all_targets as $i_target) {
					if (in_array($i_target['targets'], $targets))continue;
					$result[] = [
						'sel_value' => $i_target['targets']
					];		
				}			
			}
			//List all luns		
			if ( $status === 'luns') {
				$u_luns = [];
				$lunsArray = $this->listLunsGroups(['gr_name' => $gr_name], $context);				
				if (!is_null($lunsArray))
					$u_luns = array_column($lunsArray,'name_luns');
				$all_luns = $this->listScstDevice("Name", $context);				
				foreach ($all_luns as $i_luns) {				
				   if (!in_array($i_luns, $u_luns, true)){							
						$result[] = [
							'sel_value' => $i_luns
						];		
					}
				}				
			}
			return $result;
		}
		if ( $action === 'Delete') {
			//List  targets	in Group	
			if ( $status === 'targets') {		
				foreach ($targets as $i_target) {
					$result[] = [
						'sel_value' => $i_target
					];		
				}	
			}
			if ( $status === 'dinitiators') {
			    //List  initiators	in Group
				$initiators = $this->listIniGroups(['gr_name' => $gr_name], $context);
				if (!is_null($initiators)){		
					foreach ($initiators as $i_initiators) {
						$result[] = [
							'sel_value' => $i_initiators
						];		
					}
				}				
			}
			if ( $status === 'dluns') {		
				$lunsArray = $this->listLunsGroups(['gr_name' => $gr_name], $context);
				if (!is_null($lunsArray)) {
					$luns = array_column($lunsArray,'name_luns');
					foreach ($luns as $i_luns) {
						$result[] = [
							'sel_value' => $i_luns
						];
					}
				}
			}			
		return $result;
		}
	}

	function add_del_TgtGroups($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);
		if ( $params['action'] === 'Create' ||  $params['action'] === 'Add')
			$action = '-add_group';
		if ( $params['action'] === 'Delete')
			$action = '-rem_group';
			
			$driver = $this->getDriverTgt(['targets' => $params['target']], $context);
            $cmdArgs = [
                $action,   escapeshellarg($params['gr_name']),
                '-driver', escapeshellarg($driver),
                '-target', escapeshellarg($params['target']),
                '-noprompt'
            ];
			$cmd = new \OMV\System\Process('scstadmin', $cmdArgs);
			$cmd->setRedirect2to1();
			$cmd->execute($output);				
	}
	
	function add_del_IniGroups($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);
		$path_ok = false;
		$driver = $this->getDriverTgt(['targets' => $params['target']], $context);
        $mpath = '/sys/kernel/scst_tgt/targets/' . $driver . '/'
            . $params['target'] . '/ini_groups/'
            . $params['gr_name'] . '/initiators/'
            . $params['initiator'];        
        $mpath = trim($mpath);
		
		if ( $params['action'] === 'Add'){
			$action = '-add_init';
			$path_ok = !file_exists($mpath);
		}	
		if ( $params['action'] === 'Delete'){
			$action = '-rem_init';
			$path_ok = file_exists($mpath);				
		}
		if ($path_ok) {
            $cmdArgs = [
                $action,   escapeshellarg($params['initiator']),
                '-driver', escapeshellarg($driver),
                '-target', escapeshellarg($params['target']),
                '-group',  escapeshellarg($params['gr_name']),
                '-noprompt'
            ];
            $cmd = new \OMV\System\Process('scstadmin', $cmdArgs);
            $cmd->setRedirect2to1();                
            $cmd->execute($output); 			
		}						
	}

	function add_del_LunGroups($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);
		$path_ok = false;
		$driver = $this->getDriverTgt(['targets' => $params['target']], $context);
		$mpath = '/sys/kernel/scst_tgt/targets/'.$driver.'/'
		.$params['target'].'/ini_groups/'
		.$params['gr_name'].'/luns/'.$params['num_luns'].'/device/prod_id';		
		$mpath = trim($mpath);

		if ( $params['action'] === 'Add'){				
			$action = '-add_lun';
			$path_ok = !file_exists($mpath);
			
			
		}	
		if ( $params['action'] === 'Delete'){
			$action = '-rem_lun';
			$path_ok = file_exists($mpath);	
		}
		if ($path_ok) {
			$cmdArgs = [
				$action,   escapeshellarg((string)$params['num_luns']),
				'-driver', escapeshellarg($driver),
				'-target', escapeshellarg($params['target']),
				'-group',  escapeshellarg($params['gr_name']),
				'-device', escapeshellarg($params['device'])
			];

			// Device read_only
			if ($params['action'] === 'Add') {
				$readOnly = !empty($params['read_only']) ? '1' : '0';
				$cmdArgs[] = '-attributes';
				$cmdArgs[] = escapeshellarg('read_only=' . $readOnly);
			}

			$cmdArgs[] = '-noprompt';

			$cmd = new \OMV\System\Process('scstadmin', $cmdArgs);
			$cmd->setRedirect2to1();
			$cmd->execute($output);
		}		
	}	
		
	function setEditGroups($params, $context){
		// Validate the RPC caller context.
		$this->validateMethodContext($context, [
		"role" => OMV_ROLE_ADMINISTRATOR
		]);				
		$gr_name = trim($params['gr_name']);
		$action = trim($params['action']);
		$status = trim($params['status']);
		// Split comma-separated string into an array if provided
		if (is_string($params['sel_value'])) {
			$params['sel_value'] = array_filter(array_map('trim', explode(',', $params['sel_value'])));
		}
		$tgt_groups = $this->listTgtGroups(['gr_name' => $gr_name], $context);		
		$targets = explode(',', $tgt_groups[0]['targets']);
		$mParams = [
			'action'  => $action,
			'gr_name' => $gr_name
		];
			//New group
		if ( $status === 'group'){
			$sel_groups = $this->listTgtGroups(['gr_name' => $gr_name], $context);
			if (empty($sel_groups)){
				//New group	
				foreach ($params['sel_value'] as $i_target) {
					$mParams['target']  = $i_target;
					$this->add_del_TgtGroups($mParams, $context);	
				}
			} else {
				throw new \OMV\Exception("This group is already present");
			}		
		}

		if ( $status === 'targets'){
		//Add-Delete targets			
			foreach ($params['sel_value'] as $i_target) {
				if (!($action === 'Delete')){

					$mParams['target']  = $i_target;
					$this->add_del_TgtGroups($mParams, $context);
				}
				//If there are Initiators in the Group, we add them.
				$initiators = $this->listIniGroups(['gr_name' => $gr_name], $context);
				if (!is_null($initiators)){	
					foreach ($initiators as $i_initiators) {						
						$mParams['target']  = $i_target;
						$mParams['initiator']  = $i_initiators;
						$this->add_del_IniGroups($mParams, $context);
					}				
				}
				//If there are Luns in the Group, we add them.
				$luns = $this->listLunsGroups(['gr_name' => $gr_name], $context);
				if (!is_null($luns)) {				
					foreach ($luns as $i_lun) {				
						$mParams['target']  = $i_target;
						$mParams['device']  = $i_lun['name_luns'];
						$mParams['num_luns']  = $i_lun['num_luns'];
						$mParams['read_only'] = !empty($i_lun['read_only']);
						$this->add_del_LunGroups($mParams, $context);				
					}
				}
				if ($action === 'Delete'){
					$mParams['target']  = $i_target;
					$this->add_del_TgtGroups($mParams, $context);
				}				
			}
		}
		
		if ( $status === 'initiators'){
		//Add initiators
			//Apply to all Targets in the Group.
			foreach ($targets as $i_target) {						
				$mParams['target']  = $i_target;
				$mParams['initiator']  = $params['initiator'];
				$this->add_del_IniGroups($mParams, $context);
			}
		}
		if ( $status === 'dinitiators'){
		//Delete initiators
			foreach ($params['sel_value'] as $i_initiators) {
				//Apply to all Targets in the Group.
				foreach ($targets as $i_target) {										 
					$mParams['target']  = $i_target;
					$mParams['initiator']  = $i_initiators;
					$this->add_del_IniGroups($mParams, $context);
				}
			}
		}
		
		if ( $status === 'luns'){
		//Add LUN(s)
			foreach ($params['sel_value'] as $i_lun) {					
				$lunsArray = $this->listLunsGroups(['gr_name' => $gr_name], $context);
				$lun = '0';
				if (!is_null($lunsArray)) {
					$num_array = array_column($lunsArray,'num_luns');
					$lun = $this->new_Nun(['num_array' => $num_array], $context);	
				}
				//Apply to all Targets in the Group.				
				foreach ($targets as $i_target) {				
					$mParams['target']  = $i_target;
					$mParams['device']  = $i_lun;
					$mParams['num_luns']  = $lun;
					$mParams['read_only'] = !empty($params['read_only']);
					$this->add_del_LunGroups($mParams, $context);				
				}
			}
		}
		
		if ( $status === 'dluns'){
		//Delete LUN(s)
			foreach ($params['sel_value'] as $i_lun) {							
				$lunsArray = $this->listLunsGroups(['gr_name' => $gr_name], $context);
				if (is_null($lunsArray)) return null;
				//Apply to all Targets in the Group.
				foreach ($targets as $i_target) {
					$index = array_search($i_lun, array_column($lunsArray, 'name_luns'), true);
					if ($index !== false) {
						$lun = $lunsArray[$index]['num_luns'];
					} else {
						return null;
					}				
					$mParams['target']  = $i_target;
					$mParams['device']  = $i_lun;
					$mParams['num_luns']  = $lun;
					$this->add_del_LunGroups($mParams, $context);											
				}
			}
		}		
	}		

	public function getDetail($params, $context) {
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);

		$groupName = trim($params['gr_name'] ?? '');
		if ($groupName === '') return "Usage: group name is required.";

		$sysfsDir = "/sys/kernel/scst_tgt/targets";
		if (!is_dir($sysfsDir)) return "Error: SCST is not running or sysfs is not mounted.";

		// Find all unique targets containing the specified initiator group
		$matchedTargets = [];
		foreach (glob("{$sysfsDir}/*/*/ini_groups/" . basename($groupName), GLOB_ONLYDIR) ?: [] as $groupPath) {
			$matchedTargets[basename(dirname(dirname($groupPath)))] = true;
		}

		if (empty($matchedTargets)) return "Group '{$groupName}' not found.";

		$output = [];
		foreach (array_keys($matchedTargets) as $tgt) {
			$drv = $this->getDriverTgt(['targets' => $tgt], $context);
			if (!$drv || $drv === 'copy_manager') continue;

			$tgtPath = "{$sysfsDir}/{$drv}/{$tgt}";
			$groupPath = "{$tgtPath}/ini_groups/" . basename($groupName);
			$enFile = "{$tgtPath}/enabled";
			$tgtState = file_exists($enFile) ? (trim(file_get_contents($enFile)) === "1" ? "[ENABLED]" : "[DISABLED]") : "";

			// Fetch portal details (for iSCSI) or HBA adapter model (for FC/SRP) and link speed
			$portalInfo = $this->listPortalTgt(['target' => $tgt], $context);
			$portsVal = $portalInfo['ports'] ?? '';
			$portsStr = is_array($portsVal) ? implode(', ', $portsVal) : $portsVal;
			$linkSpeed = $this->getLinkSpeed($tgt, $context);
			$portLabel = ($drv === "iscsi") ? "Portals" : "Adapter";

			$output[] = "Driver: {$drv}";
			$output[] = "Target: {$tgt} {$tgtState}";
			if ($portsStr !== "") {
				$speedSuffix = ($linkSpeed !== "") ? " ({$linkSpeed})" : "";
				$output[] = "{$portLabel}: {$portsStr}{$speedSuffix}";
			} elseif ($linkSpeed !== "") {
				$output[] = "Link Speed: {$linkSpeed}";
			}
			$output[] = "";

			// --- SECTION 1: INITIATORS IN THE GROUP ---
			$output[] = "Initiators in group '{$groupName}':";
			$output[] = "    Initiator                      Status";
			$output[] = "    ---------                      ------";

			$initPath = "{$groupPath}/initiators";
			// Exclude SCST sysfs management file 'mgmt'
			$initiators = is_dir($initPath) ? array_diff(scandir($initPath), ['.', '..', 'mgmt']) : [];

			if (empty($initiators)) {
				$output[] = "    (No initiators found)";
			} else {
				foreach ($initiators as $init) {
					$sessDir = "{$tgtPath}/sessions/{$init}";
					if (!is_dir($sessDir)) {
						$output[] = sprintf("    %-30s %-12s", $init, "DISCONNECTED");
						continue;
					}

					$output[] = sprintf("    %-30s %-12s", $init, "CONNECTED");

					if ($drv === "iscsi") {
						$ipAddr = "";
						foreach (array_diff(scandir($sessDir), ['.', '..']) as $item) {
							if (preg_match('/^\d+\.\d+\.\d+\.\d+$/', $item)) {
								$ipAddr = $item;
								break;
							}
						}
						if ($ipAddr !== "") $output[] = "        ├── IP Address : {$ipAddr}";
					} else {
						$wwn = file_exists("{$sessDir}/initiator_name") ? str_replace(' ', '', trim(file_get_contents("{$sessDir}/initiator_name"))) : "";
						if ($wwn !== "") $output[] = "        ├── Client WWN : {$wwn}";
					}

					if (file_exists("{$sessDir}/read_io_count_kb")) {
						$rBytes = (float)trim(file_get_contents("{$sessDir}/read_io_count_kb")) * 1024;
						$wBytes = (float)trim(file_get_contents("{$sessDir}/write_io_count_kb")) * 1024;
						$output[] = "        ├── Traffic    : Read " . $this->formatBytes($rBytes) . " / Write " . $this->formatBytes($wBytes);
					} elseif (file_exists("{$sessDir}/read_cmd_count")) {
						$r = trim(file_get_contents("{$sessDir}/read_cmd_count"));
						$w = trim(file_get_contents("{$sessDir}/write_cmd_count"));
						$output[] = "        ├── IO Commands: Read {$r} / Write {$w}";
					}

					$mtime = @filemtime($sessDir);
					$output[] = "        └── Connected  : since " . ($mtime ? date("Y-m-d H:i:s", $mtime) : "unknown");
				}
			}
			$output[] = "";

			// --- SECTION 2: ASSIGNED LUNs ---
			$output[] = "Assigned LUNs in group '{$groupName}':";
			$output[] = "    LUN  Device               Size      Perm";
			$output[] = "    ----------------------------------------";

			$lunsPath = "{$groupPath}/luns";
			// Exclude SCST sysfs management file 'mgmt'
			$luns = is_dir($lunsPath) ? array_diff(scandir($lunsPath), ['.', '..', 'mgmt']) : [];
			$hasLuns = false;

			foreach ($luns as $lunNum) {
				$lunDir = "{$lunsPath}/{$lunNum}";
				if (!is_dir($lunDir)) continue;
				$hasLuns = true;

				if (!is_link("{$lunDir}/device")) {
					$output[] = sprintf("    %-4s %-20s %-9s %s", $lunNum, "unknown", "-", "-");
					continue;
				}

				$link = readlink("{$lunDir}/device");
				$devName = basename((substr($link, 0, 1) !== '/') ? realpath("{$lunDir}/{$link}") : realpath($link));
				$devPath = "/sys/kernel/scst_tgt/devices/{$devName}";

				$bytes = 0.0;
				if (file_exists("{$devPath}/size")) {
					$bytes = (float)trim(file_get_contents("{$devPath}/size"));
				} elseif (file_exists("{$devPath}/size_mb")) {
					$bytes = (float)trim(file_get_contents("{$devPath}/size_mb")) * 1048576;
				}

				$sizeStr = ($bytes > 0) ? $this->formatBytes($bytes, 1) : "-";
				$lunRo = file_exists("{$lunDir}/read_only") && strpos(trim(file_get_contents("{$lunDir}/read_only")), "1") === 0;
				$devRo = file_exists("{$devPath}/read_only") && strpos(trim(file_get_contents("{$devPath}/read_only")), "1") === 0;
				$perm = ($lunRo || $devRo) ? "RO" : "RW";

				$output[] = sprintf("    %-4s %-20s %-9s %s", $lunNum, $devName, $sizeStr, $perm);
			}

			if (!$hasLuns) $output[] = "    (No LUNs assigned)";
			$output[] = "";

			// --- SECTION 3: ALL DETECTED INITIATORS ---
			$output = array_merge($output, $this->formatDetectedSessions($tgtPath, $tgt, $enFile));

			$output[] = "----------------------------------------------------";
			$output[] = "";
		}

		return empty($output) ? "Group '{$groupName}' not found." : implode("\n", $output);
	}

	private function formatDetectedSessions($tgtPath, $tgt, $enFile) {
		$lines = ["All Detected Initiators on Target '{$tgt}':"];
		$sessPath = "{$tgtPath}/sessions";
		$hasSessions = false;

		if (is_dir($sessPath)) {
			foreach (array_diff(scandir($sessPath), ['.', '..']) as $sessName) {
				$sessDir = "{$sessPath}/{$sessName}";
				if (!is_dir($sessDir)) continue;
				$hasSessions = true;

				$name = $sessName;
				if (file_exists("{$sessDir}/initiator_name")) {
					$raw = str_replace(' ', '', trim(file_get_contents("{$sessDir}/initiator_name")));
					if ($raw !== '') $name = $raw;
				}
				$lines[] = "    {$name}";
			}
		}

		if (!$hasSessions) {
			$isDisabled = (file_exists($enFile) && trim(file_get_contents($enFile)) === "0");
			$lines[] = $isDisabled ? "    (No initiators detected - target port is currently DISABLED)" : "    (No initiators detected on this port)";
		}

		$lines[] = "";
		return $lines;
	}
}
