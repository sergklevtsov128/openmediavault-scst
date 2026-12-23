<?php

namespace OMV\System\Storage\Backend;

require_once(__DIR__ . "/scsthiddentrait.inc");

class ScstHiddenSD extends SD
{
    use ScstHiddenTrait;

    public function isTypeOf($deviceFile)
    {
        return parent::isTypeOf($deviceFile) && $this->isWipeProtectedDisk($deviceFile);
    }

    public function getImpl($args)
    {
        return new \OMV\System\Storage\StorageDeviceScstHidden(parent::getImpl($args));
    }
}
