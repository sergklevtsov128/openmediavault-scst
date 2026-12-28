<?php
// This file is part of the openmediavault-scst plugin (not part of core OpenMediaVault).
// License: GPL-3.0-or-later

namespace OMV\System\Storage;

class StorageDeviceScstHidden extends StorageDevice implements SmartInterface
{
    private $wrapped;

    public function __construct($wrapped)
    {
        $this->wrapped = $wrapped;
        parent::__construct($wrapped->getDeviceFile());
    }

    public function isReadOnly()
    {
        return true;
    }

    public function isRaid()
    {
        return true;
    }

    public function hasFilesystem()
    {
        return true;
    }

    public function getSmartDeviceType()
    {
        return method_exists($this->wrapped, 'getSmartDeviceType')
            ? $this->wrapped->getSmartDeviceType()
            : '';
    }

    public function getSmartInformation()
    {
        if (method_exists($this->wrapped, 'getSmartInformation')) {
            return $this->wrapped->getSmartInformation();
        }
        throw new \OMV\Exception("SMART is not supported on this device.");
    }

    public function executeSmartSelfTest($test)
    {
        if (method_exists($this->wrapped, 'executeSmartSelfTest')) {
            return $this->wrapped->executeSmartSelfTest($test);
        }
        throw new \OMV\Exception("SMART self-test is not supported on this device.");
    }

    public function __call($name, $arguments)
    {
        return call_user_func_array([$this->wrapped, $name], $arguments);
    }
}

