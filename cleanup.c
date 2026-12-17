/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cleanup.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/17 16:00:05 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/17 16:00:06 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	cleanup(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->dinit)
	{
		free(sim->dongles[i].queue.data);
		i++;
	}
	i = 0;
	while (i < sim->cinit)
	{
		pthread_mutex_destroy(&sim->coders[i].mtx);
		i++;
	}
	free(sim->dongles);
	free(sim->coders);
	if (sim->sinit)
	{
		pthread_mutex_destroy(&sim->mtx);
		pthread_mutex_destroy(&sim->sched_mtx);
		pthread_cond_destroy(&sim->sched_cond);
	}
}
