/*
 * Copyright 2026 Jan-Willem Smaal <usenet@gispen.org>
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file main.c
 * @brief Entry point for the MIDI-CI Property Exchange Explorer application.
 *
 * Initializes the MIDI UART device (``midi0``), starts the MIDI-CI Explorer
 * engine with a random 28-bit MUID, and binds it to the ``midi_ci`` Zephyr
 * Shell command group.
 *
 * @author Jan-Willem Smaal <usenet@gispen.org>
 * @date 2026-12-13
 */

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "midi_ci_explorer.h"
#include "midi_ci_shell.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

static struct midi_ci_explorer explorer;

int main(void)
{
	const struct device *midi_dev = DEVICE_DT_GET(DT_NODELABEL(midi0));
	int ret;

	if (!device_is_ready(midi_dev)) {
		LOG_ERR("MIDI device %s is not ready", midi_dev->name);
		return -ENODEV;
	}

	ret = midi_ci_explorer_init(&explorer, midi_dev);
	if (ret != 0) {
		LOG_ERR("midi_ci_explorer_init failed: %d", ret);
		return ret;
	}

	ret = midi_ci_shell_bind(&explorer);
	if (ret != 0) {
		LOG_ERR("midi_ci_shell_bind failed: %d", ret);
		return ret;
	}

	LOG_INF("MIDI-CI Property Exchange Explorer ready on %s (MUID 0x%07X)",
		midi_dev->name, midi_ci_explorer_get_local_muid(&explorer));
	LOG_INF("Use 'midi_ci discover', 'midi_ci pe_cap', 'midi_ci get', "
		"'midi_ci set', or 'midi_ci status'");

	return 0;
}
