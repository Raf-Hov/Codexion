/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/17 16:00:34 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/17 16:00:36 by rafhovha         ###   ########.fr       */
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

void	sift_up(t_heap *h, int i)
{
	int	p;

	while (i > 0)
	{
		p = (i - 1) / 2;
		if (!req_less(&h->data[i], &h->data[p]))
			break ;
		swap_req(&h->data[i], &h->data[p]);
		i = p;
	}
}

void	sift_down(t_heap *h, int i)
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
	if (h->size >= h->cap)
		return ;
	h->data[h->size] = req;
	h->size++;
	sift_up(h, h->size - 1);
}
