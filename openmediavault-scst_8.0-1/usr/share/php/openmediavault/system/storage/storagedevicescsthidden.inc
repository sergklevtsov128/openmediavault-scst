<?php

namespace OMV\System\Storage;

class StorageDeviceScstHidden extends StorageDevice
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

    public function __call($name, $arguments)
    {
        return call_user_func_array([$this->wrapped, $name], $arguments);
    }
}
