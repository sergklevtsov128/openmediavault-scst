<?php
// This file is part of the openmediavault-scst plugin (not part of core OpenMediaVault).
// License: GPL-3.0-or-later

namespace OMV\System\Storage\Backend;

require_once(__DIR__ . "/scsthiddentrait.inc");

class ScstHiddenSD extends SD
{
    use ScstHiddenTrait;

    public function isTypeOf($deviceFile)
    {
        return parent::isTypeOf($deviceFile) && $this->isScstHiddenDevice($deviceFile);
    }

    public function getImpl($args)
    {
        return new \OMV\System\Storage\StorageDeviceScstHidden(parent::getImpl($args));
    }
}
