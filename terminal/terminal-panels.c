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

/*
 * The panel area of a terminal window: one notebook, or a tree of GtkPaneds with
 * a notebook in every leaf. This file only knows about the layout; what happens
 * to the terminals in the notebooks is up to TerminalWindow.
 *
 * The area is a GtkOverlay, so the drop indicator can be drawn above the panels
 * without taking any pointer events from them.
 */

#include "terminal-panels.h"



/* the part of a panel's body, from each edge, that splits it */
#define SPLIT_EDGE 0.3
/* thickness of the indicator's lines */
#define LINE_WIDTH 3
/* how far beside its label a tab still counts as hit: the padding the theme puts around it */
#define TAB_SLACK 24

#define PANELS_DATA "terminal-panels"



typedef struct
{
  GtkWidget *root; /* holds the topmost notebook or paned */
  GtkWidget *indicator;
  GdkRectangle rect;
  gboolean insert_bar;
} PanelsData;



static PanelsData *
get_data (GtkWidget *panels)
{
  return g_object_get_data (G_OBJECT (panels), PANELS_DATA);
}



static gboolean
indicator_draw (GtkWidget *widget,
                cairo_t *cr,
                PanelsData *data)
{
  GtkStyleContext *context = gtk_widget_get_style_context (widget);
  GdkRGBA color;
  const GdkRectangle *r = &data->rect;

  if (!gtk_style_context_lookup_color (context, "theme_selected_bg_color", &color))
    gdk_rgba_parse (&color, "#3584e4");

  if (data->insert_bar)
    {
      gdk_cairo_set_source_rgba (cr, &color);
      gdk_cairo_rectangle (cr, r);
      cairo_fill (cr);
    }
  else
    {
      cairo_set_source_rgba (cr, color.red, color.green, color.blue, 0.2);
      gdk_cairo_rectangle (cr, r);
      cairo_fill (cr);

      gdk_cairo_set_source_rgba (cr, &color);
      cairo_set_line_width (cr, LINE_WIDTH);
      cairo_rectangle (cr, r->x + LINE_WIDTH / 2.0, r->y + LINE_WIDTH / 2.0,
                       MAX (r->width - LINE_WIDTH, 0), MAX (r->height - LINE_WIDTH, 0));
      cairo_stroke (cr);
    }

  return TRUE;
}



GtkWidget *
terminal_panels_new (void)
{
  PanelsData *data = g_new0 (PanelsData, 1);
  GtkWidget *panels = gtk_overlay_new ();

  g_object_set_data_full (G_OBJECT (panels), PANELS_DATA, data, g_free);

  data->root = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_container_add (GTK_CONTAINER (panels), data->root);
  gtk_widget_show (data->root);

  data->indicator = gtk_drawing_area_new ();
  gtk_overlay_add_overlay (GTK_OVERLAY (panels), data->indicator);
  gtk_overlay_set_overlay_pass_through (GTK_OVERLAY (panels), data->indicator, TRUE);
  gtk_widget_set_no_show_all (data->indicator, TRUE);
  g_signal_connect (G_OBJECT (data->indicator), "draw", G_CALLBACK (indicator_draw), data);

  return panels;
}



void
terminal_panels_set_root (GtkWidget *panels,
                          GtkWidget *notebook)
{
  gtk_box_pack_start (GTK_BOX (get_data (panels)->root), notebook, TRUE, TRUE, 0);
}



static void
collect (GtkWidget *widget,
         GList **list)
{
  if (GTK_IS_NOTEBOOK (widget))
    {
      *list = g_list_prepend (*list, widget);
    }
  else if (GTK_IS_PANED (widget))
    {
      GtkWidget *first = gtk_paned_get_child1 (GTK_PANED (widget));
      GtkWidget *second = gtk_paned_get_child2 (GTK_PANED (widget));

      if (first != NULL)
        collect (first, list);
      if (second != NULL)
        collect (second, list);
    }
}



/* the notebooks, left to right and top to bottom; free the list with g_list_free() */
GList *
terminal_panels_list (GtkWidget *panels)
{
  GList *children, *lp;
  GList *list = NULL;

  children = gtk_container_get_children (GTK_CONTAINER (get_data (panels)->root));
  for (lp = children; lp != NULL; lp = lp->next)
    collect (lp->data, &list);
  g_list_free (children);

  return g_list_reverse (list);
}



guint
terminal_panels_count (GtkWidget *panels)
{
  GList *list = terminal_panels_list (panels);
  guint count = g_list_length (list);

  g_list_free (list);
  return count;
}



/* puts "replacement", which has no parent, where "widget" is; "widget" is taken out */
static void
replace_widget (GtkWidget *widget,
                GtkWidget *replacement)
{
  GtkWidget *parent = gtk_widget_get_parent (widget);

  if (GTK_IS_PANED (parent))
    {
      gboolean first = gtk_paned_get_child1 (GTK_PANED (parent)) == widget;
      gint position = gtk_paned_get_position (GTK_PANED (parent));

      gtk_container_remove (GTK_CONTAINER (parent), widget);
      if (first)
        gtk_paned_pack1 (GTK_PANED (parent), replacement, TRUE, FALSE);
      else
        gtk_paned_pack2 (GTK_PANED (parent), replacement, TRUE, FALSE);
      gtk_paned_set_position (GTK_PANED (parent), position);
    }
  else
    {
      gtk_container_remove (GTK_CONTAINER (parent), widget);
      gtk_box_pack_start (GTK_BOX (parent), replacement, TRUE, TRUE, 0);
    }
}



/* splits the panel "target" in half and puts "notebook" on the side given by "zone" */
void
terminal_panels_split (GtkWidget *panels,
                       GtkWidget *target,
                       GtkWidget *notebook,
                       TerminalDropZone zone)
{
  gboolean horizontal = zone == TERMINAL_DROP_LEFT || zone == TERMINAL_DROP_RIGHT;
  gboolean before = zone == TERMINAL_DROP_LEFT || zone == TERMINAL_DROP_TOP;
  GtkAllocation allocation;
  GtkWidget *paned;

  g_return_if_fail (zone >= TERMINAL_DROP_LEFT);

  gtk_widget_get_allocation (target, &allocation);

  paned = gtk_paned_new (horizontal ? GTK_ORIENTATION_HORIZONTAL : GTK_ORIENTATION_VERTICAL);
  gtk_paned_set_wide_handle (GTK_PANED (paned), TRUE);

  g_object_ref (target);
  replace_widget (target, paned);
  gtk_paned_pack1 (GTK_PANED (paned), before ? notebook : target, TRUE, FALSE);
  gtk_paned_pack2 (GTK_PANED (paned), before ? target : notebook, TRUE, FALSE);
  g_object_unref (target);

  gtk_paned_set_position (GTK_PANED (paned), (horizontal ? allocation.width : allocation.height) / 2);

  gtk_widget_show (notebook);
  gtk_widget_show (paned);
}



static gboolean
unref_idle (gpointer object)
{
  g_object_unref (object);
  return G_SOURCE_REMOVE;
}



/*
 * Takes a panel out of the tree and destroys it: the split it was part of is
 * replaced by its other half. The last panel can't be removed. Returns the panel
 * of the other half that was next to the removed one.
 */
GtkWidget *
terminal_panels_remove (GtkWidget *panels,
                        GtkWidget *notebook)
{
  GtkWidget *paned = gtk_widget_get_parent (notebook);
  GtkWidget *sibling, *neighbour;
  gboolean first;

  g_return_val_if_fail (GTK_IS_PANED (paned), NULL);

  first = gtk_paned_get_child1 (GTK_PANED (paned)) == notebook;
  sibling = first ? gtk_paned_get_child2 (GTK_PANED (paned)) : gtk_paned_get_child1 (GTK_PANED (paned));

  /* we may be called from a signal of this notebook, so it has to stay valid a little longer */
  g_idle_add (unref_idle, g_object_ref (notebook));

  g_object_ref (sibling);
  g_object_ref (paned);
  gtk_container_remove (GTK_CONTAINER (paned), sibling);
  replace_widget (paned, sibling);
  gtk_widget_destroy (paned);
  g_object_unref (paned);
  g_object_unref (sibling);

  for (neighbour = sibling; GTK_IS_PANED (neighbour);)
    neighbour = first ? gtk_paned_get_child1 (GTK_PANED (neighbour)) : gtk_paned_get_child2 (GTK_PANED (neighbour));

  return neighbour;
}



/* the allocation of "widget" in the coordinates of "relative_to" */
static gboolean
get_rect (GtkWidget *widget,
          GtkWidget *relative_to,
          GdkRectangle *rect)
{
  if (!gtk_widget_get_mapped (widget)
      || !gtk_widget_translate_coordinates (widget, relative_to, 0, 0, &rect->x, &rect->y))
    return FALSE;

  rect->width = gtk_widget_get_allocated_width (widget);
  rect->height = gtk_widget_get_allocated_height (widget);
  return TRUE;
}



static gboolean
contains (const GdkRectangle *rect,
          gint x,
          gint y)
{
  return x >= rect->x && x < rect->x + rect->width && y >= rect->y && y < rect->y + rect->height;
}



/* the part of a notebook that shows the page, and the part with the tabs */
static gboolean
get_areas (GtkWidget *notebook,
           GtkWidget *relative_to,
           GdkRectangle *body,
           GdkRectangle *strip)
{
  GtkNotebook *book = GTK_NOTEBOOK (notebook);
  GtkWidget *page = gtk_notebook_get_nth_page (book, gtk_notebook_get_current_page (book));
  GdkRectangle all;

  if (page == NULL || !get_rect (notebook, relative_to, &all) || !get_rect (page, relative_to, body))
    return FALSE;

  *strip = all;
  if (!gtk_notebook_get_show_tabs (book))
    {
      strip->width = strip->height = 0;
      return TRUE;
    }

  switch (gtk_notebook_get_tab_pos (book))
    {
    case GTK_POS_BOTTOM:
      strip->y = body->y + body->height;
      strip->height = all.y + all.height - strip->y;
      break;

    case GTK_POS_LEFT:
      strip->width = body->x - all.x;
      break;

    case GTK_POS_RIGHT:
      strip->x = body->x + body->width;
      strip->width = all.x + all.width - strip->x;
      break;

    default: /* GTK_POS_TOP */
      strip->height = body->y - all.y;
      break;
    }

  return TRUE;
}



static gboolean
has_vertical_tabs (GtkWidget *notebook)
{
  GtkPositionType position = gtk_notebook_get_tab_pos (GTK_NOTEBOOK (notebook));

  return position == GTK_POS_LEFT || position == GTK_POS_RIGHT;
}



/* the page whose tab is at the given point, or NULL */
GtkWidget *
terminal_panels_tab_at (GtkWidget *notebook,
                        GtkWidget *relative_to,
                        gint x,
                        gint y)
{
  gboolean vertical = has_vertical_tabs (notebook);
  GdkRectangle body, strip, tab;
  GtkWidget *page, *found = NULL;
  gint i, distance, best = TAB_SLACK + 1;

  if (!get_areas (notebook, relative_to, &body, &strip) || !contains (&strip, x, y))
    return NULL;

  for (i = 0; (page = gtk_notebook_get_nth_page (GTK_NOTEBOOK (notebook), i)) != NULL; i++)
    {
      /* tabs scrolled out of sight are not mapped */
      if (!get_rect (gtk_notebook_get_tab_label (GTK_NOTEBOOK (notebook), page), relative_to, &tab))
        continue;

      if (vertical)
        distance = MAX (MAX (tab.y - y, y - (tab.y + tab.height)), 0);
      else
        distance = MAX (MAX (tab.x - x, x - (tab.x + tab.width)), 0);

      if (distance < best)
        {
          best = distance;
          found = page;
        }
    }

  return found;
}



/* a drop on the tab strip: between which tabs? */
static void
locate_in_strip (GtkWidget *panels,
                 GtkWidget *notebook,
                 const GdkRectangle *strip,
                 gint x,
                 gint y,
                 gint own,
                 TerminalDrop *drop)
{
  GtkNotebook *book = GTK_NOTEBOOK (notebook);
  gboolean vertical = has_vertical_tabs (notebook);
  GdkRectangle tab;
  gint i, at = -1, edge = -1, last = -1, last_end = 0;
  gint n_pages = gtk_notebook_get_n_pages (book);

  for (i = 0; i < n_pages; i++)
    {
      if (!get_rect (gtk_notebook_get_tab_label (book, gtk_notebook_get_nth_page (book, i)), panels, &tab))
        continue;

      if (vertical ? y < tab.y + tab.height / 2 : x < tab.x + tab.width / 2)
        {
          at = i;
          edge = vertical ? tab.y : tab.x;
          break;
        }

      last = i;
      last_end = vertical ? tab.y + tab.height : tab.x + tab.width;
    }

  if (at < 0)
    {
      at = last < 0 ? n_pages : last + 1;
      edge = last < 0 ? (vertical ? strip->y : strip->x) : last_end;
    }

  /* dropping a tab in front of itself or behind itself changes nothing */
  if (own >= 0 && (at == own || at == own + 1))
    return;

  drop->zone = TERMINAL_DROP_TAB;
  drop->index = own >= 0 && at > own ? at - 1 : at;
  drop->insert_bar = TRUE;
  drop->indicator = *strip;
  if (vertical)
    {
      drop->indicator.y = CLAMP (edge - LINE_WIDTH / 2, strip->y, strip->y + strip->height - LINE_WIDTH);
      drop->indicator.height = LINE_WIDTH;
    }
  else
    {
      drop->indicator.x = CLAMP (edge - LINE_WIDTH / 2, strip->x, strip->x + strip->width - LINE_WIDTH);
      drop->indicator.width = LINE_WIDTH;
    }
}



/* a drop on a panel's body: split it, or move the tab into it */
static void
locate_in_body (GtkWidget *notebook,
                const GdkRectangle *body,
                gint x,
                gint y,
                gint own,
                TerminalDrop *drop)
{
  gint n_pages = gtk_notebook_get_n_pages (GTK_NOTEBOOK (notebook));
  gdouble fx, fy, best = SPLIT_EDGE;
  TerminalDropZone zone = TERMINAL_DROP_TAB;
  GdkRectangle shown = *body;

  /* a panel's only tab can't be split off from its own panel */
  if (own >= 0 && n_pages == 1)
    return;

  fx = (gdouble) (x - body->x) / MAX (body->width, 1);
  fy = (gdouble) (y - body->y) / MAX (body->height, 1);

  if (fx < best)
    {
      best = fx;
      zone = TERMINAL_DROP_LEFT;
    }
  if (1 - fx < best)
    {
      best = 1 - fx;
      zone = TERMINAL_DROP_RIGHT;
    }
  if (fy < best)
    {
      best = fy;
      zone = TERMINAL_DROP_TOP;
    }
  if (1 - fy < best)
    zone = TERMINAL_DROP_BOTTOM;

  switch (zone)
    {
    case TERMINAL_DROP_LEFT:
      shown.width = body->width / 2;
      break;

    case TERMINAL_DROP_RIGHT:
      shown.x += body->width / 2;
      shown.width -= body->width / 2;
      break;

    case TERMINAL_DROP_TOP:
      shown.height = body->height / 2;
      break;

    case TERMINAL_DROP_BOTTOM:
      shown.y += body->height / 2;
      shown.height -= body->height / 2;
      break;

    default:
      /* the middle of the tab's own panel: nothing to do */
      if (own >= 0)
        return;
      break;
    }

  drop->zone = zone;
  drop->index = n_pages - (own >= 0 ? 1 : 0);
  drop->insert_bar = FALSE;
  drop->indicator = shown;
}



/*
 * Works out where the tab of "dragged" would go if dropped at the given point of
 * the panel area. Returns FALSE if dropping it there would do nothing.
 */
gboolean
terminal_panels_locate (GtkWidget *panels,
                        gint x,
                        gint y,
                        GtkWidget *dragged,
                        TerminalDrop *drop)
{
  GList *list, *lp;
  GdkRectangle body, strip;
  gint own;

  drop->notebook = NULL;
  drop->zone = TERMINAL_DROP_NONE;

  list = terminal_panels_list (panels);
  for (lp = list; lp != NULL; lp = lp->next)
    {
      if (!get_areas (lp->data, panels, &body, &strip))
        continue;

      own = gtk_notebook_page_num (lp->data, dragged);
      if (contains (&strip, x, y))
        {
          drop->notebook = lp->data;
          locate_in_strip (panels, lp->data, &strip, x, y, own, drop);
          break;
        }
      else if (contains (&body, x, y))
        {
          drop->notebook = lp->data;
          locate_in_body (lp->data, &body, x, y, own, drop);
          break;
        }
    }
  g_list_free (list);

  return drop->zone != TERMINAL_DROP_NONE;
}



/* shows the indicator of "drop", or hides it when "drop" is NULL */
void
terminal_panels_show_indicator (GtkWidget *panels,
                                const TerminalDrop *drop)
{
  PanelsData *data = get_data (panels);

  if (drop == NULL)
    {
      gtk_widget_hide (data->indicator);
      return;
    }

  data->rect = drop->indicator;
  data->insert_bar = drop->insert_bar;
  gtk_widget_show (data->indicator);
  gtk_widget_queue_draw (data->indicator);
}
