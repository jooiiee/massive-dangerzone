<?php
/**
 * Inläggslista med kort och sidnumrering. Används av index, arkiv och sök.
 *
 * @package RadioScouter
 *
 * @param array $args {
 *     @type string $empty Text när listan är tom.
 * }
 */

$radioscouter_empty = isset( $args['empty'] ) ? $args['empty'] : radioscouter_option( 'no_posts_text' );

if ( have_posts() ) :
	?>
	<div class="post-grid">
		<?php
		while ( have_posts() ) :
			the_post();
			get_template_part( 'template-parts/content', 'card' );
		endwhile;
		?>
	</div>
	<?php
	radioscouter_pagination();
else :
	?>
	<div class="no-results">
		<?php if ( $radioscouter_empty ) : ?>
			<p><?php echo esc_html( $radioscouter_empty ); ?></p>
		<?php endif; ?>
		<?php get_search_form(); ?>
	</div>
	<?php
endif;
