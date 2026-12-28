<?php
// This file is part of the openmediavault-scst plugin (not part of core OpenMediaVault).
// License: GPL-3.0-or-later

require_once("openmediavault/globals.inc");
require_once("openmediavault/functions.inc");

$sdm = \OMV\System\Storage\Backend\Manager::getInstance();
$sdm->registerBackend(new \OMV\System\Storage\Backend\ScstHiddenSD());
$sdm->registerBackend(new \OMV\System\Storage\Backend\ScstHiddenDM());
$sdm->registerBackend(new \OMV\System\Storage\Backend\ScstHiddenMD());
