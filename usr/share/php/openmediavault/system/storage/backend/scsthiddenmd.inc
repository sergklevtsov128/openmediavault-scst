<?php
// This file is part of the openmediavault-scst plugin (not part of core OpenMediaVault).
// License: GPL-3.0-or-later

namespace OMV\System\Storage\Backend;

require_once(__DIR__ . "/scsthiddentrait.inc");

class ScstHiddenMD extends MD
{
    use ScstHiddenTrait;

    public function enumerate()
    {
        $devs = parent::enumerate();
        return is_array($devs) ? array_values(array_filter($devs, fn($d) => !$this->isScstHiddenDevice($d))) : $devs;
    }

    public function isTypeOf($deviceFile)
    {
        return parent::isTypeOf($deviceFile) && $this->isScstHiddenDevice($deviceFile);
    }

    public function getImpl($args)
    {
        return new \OMV\System\Storage\StorageDeviceScstHidden(parent::getImpl($args));
    }
}

