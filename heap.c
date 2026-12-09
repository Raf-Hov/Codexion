/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 15:53:53 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/09 17:10:29 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	req_less(t_req *a, t_req *b)
{
	if (a->key != b->key)
		return (a->key < b->key);
	if (a->seq != b->seq)
		return (a->seq < b->seq);
	return (a->id < b->id);
}

static void	swap_req(t_req *a, t_req *b)
{
	t_req	tmp;

	tmp = *a;
	*a = *b;
	*b = tmp;
}

static void	sift_down(t_heap *h, int i)
{
	int	l;
	int	m;

	while (1)
	{
		l = 2 * i + 1;
		m = i;
		if (l < h->size && req_less(&h->data[l], &h->data[m]))
			m = l;
		if (l + 1 < h->size && req_less(&h->data[l + 1], &h->data[m]))
			m = l + 1;
		if (m == i)
			return ;
		swap_req(&h->data[i], &h->data[m]);
		i = m;
	}
}

void	heap_push(t_heap *h, t_req req)
{
	int	i;
	int	p;

	if (h->size >= h->cap)
		return ;
	i = h->size;
	h->size++;
	h->data[i] = req;
	while (i > 0)
	{
		p = (i - 1) / 2;
		if (!req_less(&h->data[i], &h->data[p]))
			break ;
		swap_req(&h->data[i], &h->data[p]);
		i = p;
	}
}

t_req	heap_pop(t_heap *h)
{
	t_req	top;

	top = h->data[0];
	h->size--;
	h->data[0] = h->data[h->size];
	sift_down(h, 0);
	return (top);
}
