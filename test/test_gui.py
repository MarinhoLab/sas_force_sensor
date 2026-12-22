# Copyright (c) 2026 Murilo Marques Marinho
#
#    This file is part of sas_force_sensor.
#
#    sas_force_sensor is free software: you can redistribute it and/or modify
#    it under the terms of the GNU Lesser General Public License as published by
#    the Free Software Foundation, either version 3 of the License, or
#    (at your option) any later version.
#
#    sas_force_sensor is distributed in the hope that it will be useful,
#    but WITHOUT ANY WARRANTY; without even the implied warranty of
#    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#    GNU Lesser General Public License for more details.
#
#    You should have received a copy of the GNU Lesser General Public License
#    along with sas_force_sensor.  If not, see <https://www.gnu.org/licenses/>.
"""Tests of the force sensor's window, without a display and without ROS."""

import os

import pytest

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

pytest.importorskip("PyQt6", reason="The window needs the packages of requirements.txt")
pytest.importorskip("pyqtgraph", reason="The window needs the packages of requirements.txt")
pytest.importorskip("qdarktheme", reason="The window needs the packages of requirements.txt")

from PyQt6.QtWidgets import QApplication  # noqa: E402
from sas_force_sensor.gui import ForceSensorMainWindow  # noqa: E402


class FakeClient:
    """Has the values that the window reads from the shared memory."""

    def __init__(self):
        self.wrench = [0.0] * 6
        self.open = False
        self.shutdown = False

    def is_open(self):
        return self.open

    def get_wrench(self):
        return self.wrench

    def get_shutdown_flag(self):
        return self.shutdown


@pytest.fixture(scope="module")
def application():
    """Create the one application that Qt allows in a process."""
    yield QApplication.instance() or QApplication([])


@pytest.fixture
def window(application):
    """Create the window, and only update it when a test asks for it."""
    window = ForceSensorMainWindow(FakeClient())  # pyright: ignore[reportArgumentType]
    window.timer_.stop()
    yield window
    window.close()


def curves(window):
    """Return the values that each plot shows, from the oldest to the newest."""
    return [list(item.getData()[1]) for item in (window.data_fx, window.data_fy, window.data_fz,
                                                 window.data_tx, window.data_ty, window.data_tz)]


def test_shows_nothing_until_the_sensor_is_open(window):
    window.shared_memory_client.wrench = [3.0, 4.0, 0.0, 5.0, 0.0, 12.0]
    window._timer_callback()
    assert window.force_slider.value_label.text() == "Force Norm"
    assert window.fx_queue.empty()


def test_shows_the_wrench(window):
    client = window.shared_memory_client
    client.open = True
    client.wrench = [3.0, 4.0, 0.0, 5.0, 0.0, -12.0]
    window._timer_callback()
    assert window.force_slider.value_label.text() == "5.00"
    assert window.force_slider.slider.value() == 5
    assert window.torque_slider.value_label.text() == "13.00"
    assert window.torque_slider.slider.value() == 13

    client.wrench = [0.0, 0.0, 2.5, 0.0, 0.0, 0.0]
    window._timer_callback()
    assert window.force_slider.value_label.text() == "2.50"
    assert curves(window) == [[3.0, 0.0], [4.0, 0.0], [0.0, 2.5], [5.0, 0.0], [0.0, 0.0], [-12.0, 0.0]]


def test_plots_keep_the_latest_values(window):
    client = window.shared_memory_client
    client.open = True
    for i in range(250):
        client.wrench = [float(i)] * 6
        window._timer_callback()
    for curve in curves(window):
        assert curve == [float(i) for i in range(50, 250)]


def test_closes_when_the_node_shuts_down(application, window):
    window.show()
    window.shared_memory_client.shutdown = True
    window.timer_.start(1)
    assert application.exec() == 0
