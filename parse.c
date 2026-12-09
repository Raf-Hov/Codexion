/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 15:56:30 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/09 17:05:34 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	parse_num(const char *s, long *out)
{
	long	n;
	int		i;

	i = 0;
	n = 0;
	if (!s[0])
		return (0);
	while (s[i])
	{
		if (s[i] < '0' || s[i] > '9')
			return (0);
		n = n * 10 + (s[i] - '0');
		if (n > 2147483647L)
			return (0);
		i++;
	}
	*out = n;
	return (1);
}

static int	parse_sched(const char *s, t_config *cfg)
{
	if (strcmp(s, "fifo") == 0)
		cfg->sched = FIFO;
	else if (strcmp(s, "edf") == 0)
		cfg->sched = EDF;
	else
		return (0);
	return (1);
}

static void	fill_config(t_config *cfg, long *v)
{
	cfg->n = (int)v[0];
	cfg->burnout = v[1];
	cfg->compile = v[2];
	cfg->debug = v[3];
	cfg->refactor = v[4];
	cfg->required = (int)v[5];
	cfg->cooldown = v[6];
}

static int	valid_ranges(t_config *cfg)
{
	if (cfg->n < 1 || cfg->burnout < 1 || cfg->compile < 1)
		return (0);
	if (cfg->required < 1)
		return (0);
	return (1);
}

int	parse_args(int ac, char **av, t_config *cfg)
{
	long	v[7];
	int		i;

	if (ac != 9)
		return (0);
	i = 0;
	while (i < 7)
	{
		if (!parse_num(av[i + 1], &v[i]))
			return (0);
		i++;
	}
	if (!parse_sched(av[8], cfg))
		return (0);
	fill_config(cfg, v);
	return (valid_ranges(cfg));
}
