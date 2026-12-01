[![License](https://img.shields.io/badge/License-GPL%20v2-blue.svg)](https://gitlab.xfce.org/apps/xfce4-terminal/-/blob/master/COPYING)

# xfce4-terminal

Xfce Terminal is a lightweight and easy to use terminal emulator application
with many advanced features including drop down, tabs, unlimited scrolling,
full colors, fonts, transparent backgrounds, and more.

----

### Split panels (local change on top of 1.2.0)

Drag a tab by its title:

* onto the left, right, top or bottom part (30%) of a panel to split it on that
  side; a rectangle shows the half the new panel will take. Panels can be split
  any number of times.
* onto the middle of another panel, or onto a tab strip, to move it there; a bar
  shows where it goes between the other tabs. This also reorders tabs.
* onto another terminal window to do the same there, or outside the windows to
  detach it into a new window.

Escape cancels a drag. New tabs open in the active panel, the one with the
keyboard focus (the tabs of the other panels are dimmed). The tab shortcuts and
the Tabs menu act on that panel. A panel goes away when its last tab is closed or
moved out. Drag the handles between panels to resize them.

Limits: the layout is not saved with the session (the tabs are restored into one
panel); while split, the window is not snapped to the character grid. Dragging
tabs between windows or out of a window relies on X11.

----

### Homepage

[Xfce4-terminal documentation](https://docs.xfce.org/apps/xfce4-terminal/start)

### Changelog

See [NEWS](https://gitlab.xfce.org/apps/xfce4-terminal/-/blob/master/NEWS) for details on changes and fixes made in the current release.

### Performance Issues

Xfce Terminal is based on the Vte terminal widget library, just like
gnome-terminal. Vte is probably not the fastest terminal emulation library on
earth, but it's one of the best when it comes to Unicode support, and not to
forget, it's actively developed.

### Source Code Repository

[Xfce4-terminal source code](https://gitlab.xfce.org/apps/xfce4-terminal)

### Download a Release Tarball

[Xfce4-terminal archive](https://archive.xfce.org/src/apps/xfce4-terminal)
    or
[Xfce4-terminal tags](https://gitlab.xfce.org/apps/xfce4-terminal/-/tags)

### Installation

From source code repository: 

    % cd xfce4-terminal
    % meson setup build
    % meson compile -C build
    % meson install -C build

From release tarball:

    % tar xf xfce4-terminal-<version>.tar.xz
    % cd xfce4-terminal-<version>
    % meson setup build
    % meson compile -C build
    % meson install -C build

### Uninstallation

    % ninja uninstall -C build

### Reporting Bugs

Visit the [reporting bugs](https://docs.xfce.org/apps/xfce4-terminal/bugs) page to view currently open bug reports and instructions on reporting new bugs or submitting bugfixes.

