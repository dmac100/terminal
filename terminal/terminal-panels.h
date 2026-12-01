/*-
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef TERMINAL_PANELS_H
#define TERMINAL_PANELS_H

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* where a dragged tab goes, relative to a panel */
typedef enum
{
  TERMINAL_DROP_NONE,
  TERMINAL_DROP_TAB, /* into the panel's tabs */
  TERMINAL_DROP_LEFT, /* the others split the panel on that side */
  TERMINAL_DROP_RIGHT,
  TERMINAL_DROP_TOP,
  TERMINAL_DROP_BOTTOM,
} TerminalDropZone;

typedef struct
{
  GtkWidget *notebook;
  TerminalDropZone zone;
  /* TERMINAL_DROP_TAB: the position the tab ends up at, counted after it has left its old place */
  gint index;
  /* the indicator, in the coordinates of the panel area */
  GdkRectangle indicator;
  /* whether the indicator is the bar between two tabs, instead of the rectangle over a panel */
  gboolean insert_bar;
} TerminalDrop;

GtkWidget *
terminal_panels_new (void);

void
terminal_panels_set_root (GtkWidget *panels,
                          GtkWidget *notebook);

GList *
terminal_panels_list (GtkWidget *panels);

guint
terminal_panels_count (GtkWidget *panels);

void
terminal_panels_split (GtkWidget *panels,
                       GtkWidget *target,
                       GtkWidget *notebook,
                       TerminalDropZone zone);

GtkWidget *
terminal_panels_remove (GtkWidget *panels,
                        GtkWidget *notebook);

GtkWidget *
terminal_panels_tab_at (GtkWidget *notebook,
                        GtkWidget *relative_to,
                        gint x,
                        gint y);

gboolean
terminal_panels_locate (GtkWidget *panels,
                        gint x,
                        gint y,
                        GtkWidget *dragged,
                        TerminalDrop *drop);

void
terminal_panels_show_indicator (GtkWidget *panels,
                                const TerminalDrop *drop);

G_END_DECLS

#endif /* !TERMINAL_PANELS_H */
