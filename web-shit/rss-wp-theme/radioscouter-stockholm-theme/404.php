<?php
/**
 * Sidan kunde inte hittas (404)
 *
 * @package RadioScouter
 */

get_header();
?>

<main id="primary" class="site-main container container--narrow">
	<section class="error-404">
		<header class="page-header">
			<?php if ( radioscouter_option( '404_title' ) ) : ?>
				<h1 class="page-title"><?php echo esc_html( radioscouter_option( '404_title' ) ); ?></h1>
			<?php endif; ?>
			<?php if ( radioscouter_option( '404_text' ) ) : ?>
				<p class="page-subtitle"><?php echo nl2br( esc_html( radioscouter_option( '404_text' ) ) ); ?></p>
			<?php endif; ?>
		</header>

		<?php get_search_form(); ?>

		<?php if ( radioscouter_option( '404_home' ) ) : ?>
			<p class="error-404-home">
				<a class="btn btn-primary" href="<?php echo esc_url( home_url( '/' ) ); ?>"><?php echo esc_html( radioscouter_option( '404_home' ) ); ?></a>
			</p>
		<?php endif; ?>
	</section>
</main>

<?php
get_footer();
