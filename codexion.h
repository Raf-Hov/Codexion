/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/17 16:04:01 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/17 16:04:54 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# ifndef _DEFAULT_SOURCE
#  define _DEFAULT_SOURCE 1
# endif

# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <unistd.h>
# include <sys/time.h>

# define FIFO 0
# define EDF 1

typedef struct s_req
{
	long	key;
	long	seq;
	int		id;
}		t_req;

typedef struct s_heap
{
	t_req	*data;
	int		size;
	int		cap;
}		t_heap;

typedef struct s_config
{
	int		n;
	long	burnout;
	long	compile;
	long	debug;
	long	refactor;
	int		required;
	long	cooldown;
	int		sched;
}		t_config;

typedef struct s_dongle
{
	int		busy;
	long	available_at;
	t_heap	queue;
}		t_dongle;

struct	s_sim;

typedef struct s_coder
{
	int				id;
	int				compiles;
	long			last_start;
	t_dongle		*left;
	t_dongle		*right;
	pthread_mutex_t	mtx;
	pthread_t		thread;
	struct s_sim	*sim;
}		t_coder;

typedef struct s_sim
{
	t_config		cfg;
	long			start;
	long			ticket;
	int				stop;
	int				dinit;
	int				cinit;
	int				sinit;
	int				started;
	int				mon_started;
	pthread_mutex_t	mtx;
	pthread_mutex_t	sched_mtx;
	pthread_cond_t	sched_cond;
	t_dongle		*dongles;
	t_coder			*coders;
	pthread_t		monitor;
}		t_sim;

int		parse_args(int ac, char **av, t_config *cfg);
int		init_sim(t_sim *sim);
void	cleanup(t_sim *sim);
long	now_ms(void);
int		is_stopped(t_sim *sim);
void	precise_sleep(t_sim *sim, long ms);
void	log_state(t_coder *c, const char *msg);
void	declare_burnout(t_sim *sim, int id);
int		heap_init(t_heap *h, int cap);
void	heap_push(t_heap *h, t_req req);
t_req	heap_pop(t_heap *h);
void	heap_remove(t_heap *h, int id);
void	sift_up(t_heap *h, int i);
void	sift_down(t_heap *h, int i);
int		runnable(t_sim *s, t_coder *c);
void	wait_event(t_sim *s);
int		acquire(t_coder *c);
void	release_both(t_coder *c);
long	get_deadline(t_coder *c);
void	*coder_routine(void *arg);
void	wake_all(t_sim *sim);
void	stop_sim(t_sim *sim);
void	*monitor_routine(void *arg);

#endif
