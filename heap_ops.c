/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap_ops.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/17 16:00:40 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/17 16:00:41 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	heap_init(t_heap *h, int cap)
{
	h->data = malloc(sizeof(t_req) * cap);
	h->size = 0;
	h->cap = cap;
	return (h->data != NULL);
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

void	heap_remove(t_heap *h, int id)
{
	int	i;

	i = 0;
	while (i < h->size && h->data[i].id != id)
		i++;
	if (i == h->size)
		return ;
	h->size--;
	if (i == h->size)
		return ;
	h->data[i] = h->data[h->size];
	sift_up(h, i);
	sift_down(h, i);
}
