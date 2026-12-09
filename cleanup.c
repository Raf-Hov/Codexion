/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cleanup.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 15:52:16 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/09 15:58:09 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	cleanup(t_sim *sim)
{
	int i;

	i = 0;
	while (i < sim->dinit)
	{
		pthread_mutex_destroy(&sim->dongles[i].mtx);
		pthread_cond_destroy(&sim->dongles[i].cond);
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
	pthread_mutex_destroy(&sim->mtx);
}
